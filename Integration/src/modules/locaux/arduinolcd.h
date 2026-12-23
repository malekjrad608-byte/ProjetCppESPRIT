#pragma once
#include <QByteArray>
#include <QDialog>
#include <QElapsedTimer>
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
//   enregistrerTemperature() / lireTemperature() : LOCAL.TEMPERATURE dans Oracle
// =====================================================================
class ArduinoLcd
{
public:
    ArduinoLcd();
    ~ArduinoLcd();

    // portName vide : recherche automatique de la carte (vendor id / product id)
    // retour : 0 = connecte, 1 = port trouve mais impossible a ouvrir, -1 = carte introuvable
    int connect_arduino(const QString &portName = QString());
    int close_arduino();                          // 0 = ferme, 1 = deja ferme
    int write_to_arduino(const QByteArray &d);    // 0 = envoye, 1 = port ferme ou erreur
    QByteArray read_from_arduino();               // donnees recues (vide si rien)

    // INPUT : enregistre la mesure du capteur dans LOCAL.TEMPERATURE pour cette salle
    static bool enregistrerTemperature(int idLocal, double temperature);
    // OUTPUT : relit la temperature de cette salle dans Oracle (false = erreur ou pas de mesure)
    static bool lireTemperature(int idLocal, double &temperature);
    static QString derniereErreur();              // message d'erreur de ces requetes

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
//  Fenetre "Capteur + LCD" : temperature de LA SALLE SELECTIONNEE
//
//  INPUT  : capteur DHT11 -> Arduino -> "T:23.0" -> Qt -> UPDATE LOCAL (salle selectionnee)
//  OUTPUT : Oracle -> Qt (comparaison avec l'intervalle de la salle) -> Arduino
//           "L:<nom>;<temperature>;<OK|FROID|CHAUD|VIDE|CAPTEUR>" -> LCD + LED
//  Changer de salle dans la page change tout de suite la salle mesuree et affichee.
// =====================================================================
class LcdDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LcdDialog(LocalRepository *repo, QWidget *parent = nullptr);
    ~LcdDialog() override;

signals:
    void mesureRelue(const QString &heure);   // apres UPDATE puis relecture dans la base ("" = arret)
    void etatChange(const QString &texte, bool alerte);   // resume affiche sur le bouton de la page

public:
    void setSalle(int idLocal);         // 0 = aucune salle selectionnee
    void suspendre();                   // libere le port (on quitte la page Locaux)
    void reprendre();                   // reconnecte la carte si elle est branchee

private:
    static QString portArduino();       // premiere carte branchee en USB ("" si aucune)
    void remplirPorts();
    void connecter();
    void deconnecter();
    void lireCapteur();                 // INPUT : lignes envoyees par l'Arduino
    void traiterLigne(const QString &texte);
    void enregistrerMesure(double t);
    void afficher();                    // OUTPUT : relit la base, compare, envoie
    void envoyer(const QByteArray &trame);
    void setStatus(const QString &text, const QColor &color);

    LocalRepository *m_repo;
    ArduinoLcd A;                          // classe Arduino (connexion serie)
    QTimer *m_timer;
    QTimer *m_recherche;                // carte branchee apres coup : connexion toute seule
    int m_idSalle = 0;
    bool m_pret = false;                // l'Arduino a fini de redemarrer
    bool m_deconnexionVoulue = false;   // bouton Deconnecter : pas de reconnexion automatique
    bool m_erreurCapteur = false;
    int m_nbMesures = 0;                // compteur : montre que le capteur envoie bien
    QString m_heureMesure;
    double m_mesure = 0;                // derniere mesure recue
    QElapsedTimer m_ageMesure;          // invalide = aucune mesure depuis la connexion
    QByteArray m_tampon;                // fragment de ligne serie

    // (1) Arduino
    QComboBox *m_port;
    QPushButton *m_refresh;
    QPushButton *m_connect;
    QLabel *m_etatConnexion;
    // (2) Salle selectionnee (base)
    QLabel *m_mesureDirecte;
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
