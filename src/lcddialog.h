#pragma once
#include <QDialog>
#include "arduino.h"

class LocalRepository;
class LcdPreview;
class LedWidget;
class QComboBox;
class QLabel;
class QPushButton;
class QTimer;

// =====================================================================
//  Fenetre "Écran LCD" - scenario Arduino de LA salle de stock
//
//  OUTPUT (Emna) - sens unique : BASE -> Qt -> ARDUINO
//    toutes les 5 secondes (QTimer) :
//      1. Qt lit la temperature dans Oracle   (Local::lireTemperatureStock)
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
