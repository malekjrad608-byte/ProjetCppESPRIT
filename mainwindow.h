#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QByteArray>
#include "arduino.h"
#include <QPushButton>
#include <QStackedWidget>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>

class GestionEmployes;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);

private slots:
    void afficherEmployes();
    void afficherServices();
    void afficherStock();
    void afficherLocaux();
    void afficherDossiers();
    void rafraichirStatutOracle(bool retenter = false);
    void lireDepuisArduino();
    void choisirPortArduino();

private:
    QFrame *creerTopBar();
    QFrame *creerSidebar();
    QPushButton *creerBoutonMenu(const QString &icone, const QString &texte);
    QWidget *creerPageEmployes();
    QWidget *creerPagePlaceholder(const QString &titre, const QString &icone,
                                  const QString &description);
    void fadeInPage(QWidget *page);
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

    QStackedWidget *m_stack;
    GestionEmployes *m_gestionEmployes = nullptr;
    QPushButton *m_btnEmployes;
    QPushButton *m_btnServices;
    QPushButton *m_btnStock;
    QPushButton *m_btnLocaux;
    QPushButton *m_btnDossiers;

    QPushButton *m_btnOracle = nullptr;
    QPushButton *m_btnRFID = nullptr;
    Arduino m_arduino;
    QByteArray m_bufferArduino;
    QWidget *m_logoWidget;
    QPropertyAnimation *m_logoAnimation;
};

#endif