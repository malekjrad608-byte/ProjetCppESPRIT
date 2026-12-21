#pragma once
#include <QByteArray>
#include <QDialog>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QString>

class LocalRepository;
class LcdPreview;
class LedWidget;
class QComboBox;
class QLabel;
class QPushButton;
class QTimer;

// TOUT le code Arduino cote Qt est dans arduino.h / arduino.cpp :
//   1. classe Arduino   : port serie + lecture de la temperature dans la base
//   2. classe LcdDialog : fenetre "Écran LCD" (envoi toutes les 5 s)

// =====================================================================
//  Classe Arduino (modele de l'atelier) : toute la communication serie
//  entre Qt et la carte Arduino passe par cette classe.
//
//   connect_arduino()   : cherche la carte et ouvre le port (9600 bauds)
//   write_to_arduino()  : envoie des donnees a l'Arduino   (OUTPUT - Emna)
//   read_from_arduino() : lit les donnees de l'Arduino     (INPUT  - Rawand)
//   close_arduino()     : ferme le port
//   lireTemperatureStock() : lit dans Oracle la temperature a envoyer
// =====================================================================
class Arduino
{
public:
    Arduino();
    ~Arduino();

    // portName vide : recherche automatique de la carte (vendor id / product id)
    // retour : 0 = connecte, 1 = port trouve mais impossible a ouvrir, -1 = carte introuvable
    int connect_arduino(const QString &portName = QString());
    int close_arduino();                          // 0 = ferme, 1 = deja ferme
    int write_to_arduino(const QByteArray &d);    // 0 = envoye, 1 = port ferme ou erreur
    QByteArray read_from_arduino();               // donnees recues (vide si rien)

    // Lit dans Oracle LA salle de stock (il n'y en a qu'une) : id, nom et temperature.
    // retourne false si : erreur SQL, aucune salle de stock, ou pas encore de mesure
    // (dans ce dernier cas id et nom sont quand meme remplis)
    static bool lireTemperatureStock(int &id, QString &nom, double &temperature);
    static QString derniereErreur();              // message d'erreur de cette lecture

    QSerialPort *getserial() { return serial; }
    QString getarduino_port_name() const { return arduino_port_name; }
    bool estConnecte() const { return serial->isOpen(); }

private:
    QSerialPort *serial;
    // identifiants USB de l'Arduino Uno (officiel) et des clones CH340
    static const quint16 arduino_uno_vendor_id  = 9025;   // 0x2341
    static const quint16 arduino_uno_product_id = 67;     // 0x0043
    static const quint16 ch340_vendor_id        = 6790;   // 0x1A86
    QString arduino_port_name;
    bool arduino_is_available = false;
    QByteArray data;
};

// =====================================================================
//  Fenetre "Écran LCD" - scenario Arduino de LA salle de stock
//
//  OUTPUT (Emna) - sens unique : BASE -> Qt -> ARDUINO
//    toutes les 5 secondes (QTimer) :
//      1. Qt lit la temperature dans Oracle   (Arduino::lireTemperatureStock)
//      2. Qt la compare a l'intervalle 2-8    (Local::temperatureOk)
//      3. Qt envoie a l'Arduino :  L:<nom>;<temperature>;<OK|ALERTE>   (A.write_to_arduino)
//      4. Arduino : LCD 16x2 + LED verte (OK) ou rouge (ALERTE)
//      5. Qt : miroir de l'ecran + LED a l'ecran + cartes / plan a jour
//
//  Pour la demo : changer TEMPERATURE dans la base (SQL Developer + COMMIT)
//  -> en 5 s au plus, le LCD et les LED changent.
// =====================================================================
class LcdDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LcdDialog(LocalRepository *repo, QWidget *parent = nullptr);
    ~LcdDialog() override;

private:
    void remplirPorts();
    void connecter();
    void deconnecter();
    void cycle();                       // OUTPUT : lit la base, compare, envoie (toutes les 5 s)
    void setStatus(const QString &text, const QColor &color);

    LocalRepository *m_repo;
    Arduino A;                          // classe Arduino (connexion serie)
    QTimer *m_timer;

    // (1) Arduino
    QComboBox *m_port;
    QPushButton *m_refresh;
    QPushButton *m_connect;
    QLabel *m_etatConnexion;
    // (2) Salle de stock (base)
    QLabel *m_nomSalle;
    QLabel *m_tempBase;
    QLabel *m_verdict;
    QLabel *m_derniereLecture;
    // (3) Miroir de l'afficheur
    LcdPreview *m_preview;
    LedWidget *m_ledVerte;
    LedWidget *m_ledRouge;
    QLabel *m_message;
    QLabel *m_status;
};
