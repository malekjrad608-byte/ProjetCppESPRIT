#ifndef PAGEEMPLOYES_H
#define PAGEEMPLOYES_H

#include <QWidget>
#include <QByteArray>
#include "arduinorfid.h"
#include <QPushButton>
#include <QFrame>
#include <QShowEvent>
#include <QHideEvent>

class GestionEmployes;

class PageEmployes : public QWidget
{
    Q_OBJECT
public:
    explicit PageEmployes(QWidget *parent = nullptr);

    // Appele a chaque affichage : relit Oracle (services, badges, statuts...).
    void actualiser();

protected:
    // Le lecteur RFID n'occupe le port serie que lorsque la page est affichee,
    // pour le laisser libre a la balance (Services) et au LCD (Locaux).
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private slots:
    void lireDepuisArduino();
    void choisirPortArduino();

private:
    QFrame *creerTopBar();
    void rafraichirStatutArduino();
    void traiterLigneArduino(const QString &ligne);
    void verifierBadge(const QString &uid);
    bool trouverIdEmployeDuBadge(const QString &uid, int *idEmploye) const;
    QString cheminFichierBadges() const;
    QString cheminFichierHistoriqueRFID() const;
    void initialiserFichierHistoriqueRFID() const;
    void enregistrerHistoriqueBadge(const QString &uid,
                                   const QString &resultat,
                                   int idEmploye = 0,
                                   const QString &prenom = QString(),
                                   const QString &nom = QString(),
                                   const QString &poste = QString(),
                                   const QString &details = QString()) const;

    GestionEmployes *m_gestionEmployes = nullptr;
    QPushButton *m_btnRFID = nullptr;
    QString m_portChoisi;      // port choisi a la main, repris au retour sur la page
    ArduinoRfid m_arduino;
    QByteArray m_bufferArduino;
};

#endif
