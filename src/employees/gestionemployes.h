#ifndef GESTIONEMPLOYES_H
#define GESTIONEMPLOYES_H

#include <QWidget>
#include <QList>
#include "employe.h"

class QLineEdit;
class QComboBox;
class QLabel;
class QGridLayout;
class QPushButton;

class GestionEmployes : public QWidget
{
    Q_OBJECT
    friend class ServiceTests;
public:
    explicit GestionEmployes(QWidget *parent = nullptr);
    void actualiserStats();
    void focusSearch();
public slots:
    void ajouterEmploye();
    void exportLeaveCertificate();

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void modifierEmploye();
    void supprimerEmploye();
    void basculerDisponibilite();
    void verifierAdequation();
    void verifierEquilibrage();
    void onFiltresChange();
    void ouvrirPlanification();
    void ouvrirPlanificationEquipe();
    void ouvrirEvaluationEmployes();
    void detecterConflitsPlanning();

private:
    // ---- Header stats pills ----
    QLabel *m_lblDisponibles;
    QLabel *m_lblIndisponibles;
    QLabel *m_lblChargeTotale;

    // ---- Barre recherche ----
    QLineEdit *m_editRecherche;
    QComboBox *m_comboPoste;
    QComboBox *m_comboStatut;
    QComboBox *m_comboTri;

    // ---- Grid cards ----
    QGridLayout *m_gridCards;
    QWidget *m_cardsContainer;

    // ---- Detail panel ----
    QLabel *m_detailPlaceholder;
    QWidget *m_detailContent;
    QWidget *m_detailActions;
    QLabel *m_detailNom;
    QLabel *m_detailId;
    QLabel *m_detailStatut;
    QLabel *m_detailPoste;
    QLabel *m_detailCourriel;
    QLabel *m_detailTelephone;
    QLabel *m_detailCin;
    QLabel *m_detailNaissance;
    QLabel *m_detailAdresse;
    QLabel *m_detailService;
    QLabel *m_detailContrat;
    QLabel *m_detailSalaire;

    QLabel *m_detailDate;
    QLabel *m_detailCharge;
    QLabel *m_detailDispo;
    QLabel *m_detailCompetences;

    int m_idSelectionne = -1;

    // ---- Méthodes ----
    void construireUI();
    void showStatistics();
    QWidget *creerCard(const Employe &e);

    void chargerEmployes(const QString &filtre = "", const QString &tri = "date",
                         const QString &poste = "Tous les postes",
                         const QString &statut = "Tous");
    void afficherCards(const QList<Employe> &liste);
    void afficherDetail(const Employe &e);
    void effacerDetail();
    void mettreAJourStats();
    using MailboxProbe = int (*)(const QString &, QString *);
    bool ouvrirDialog(Employe &e, bool modification, MailboxProbe probe = nullptr);
    bool ouvrirDialogDemo(Employe &e, bool modification);
};

#endif