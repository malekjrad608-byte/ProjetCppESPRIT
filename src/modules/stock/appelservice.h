#pragma once
#include <QByteArray>
#include <QDialog>
#include <QTimer>
#include "arduino/arduinobalance.h"

class ArduinoUsbBadge;
class QListWidget;
class QSystemTrayIcon;

// Appel d'un service avec deux boutons Arduino (arduino/stock_services) :
// NEXT ouvre la liste puis passe au service suivant, CONFIRM affiche l'alerte.
// Le port serie est ouvert seulement quand la page Stock est affichee.
class AppelService : public QObject {
    Q_OBJECT
public:
    AppelService(ArduinoUsbBadge *badge, QWidget *fenetre);
    void setActif(bool actif);
    void traiterCommande(const QByteArray &commande);
private:
    void connecterCarte();
    void lire();
    void alerter(const QString &service);
    ArduinoUsbBadge *m_badge;
    QWidget *m_fenetre;
    ArduinoBalance m_carte;       // meme liaison serie que la balance (9600 bauds)
    QByteArray m_tampon;
    QTimer m_minuterie;
    QDialog *m_dialogue;
    QListWidget *m_services;
    QSystemTrayIcon *m_notification = nullptr;
    bool m_actif = false;
};
