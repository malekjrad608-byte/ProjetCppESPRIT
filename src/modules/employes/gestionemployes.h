#ifndef GESTIONEMPLOYES_H
#define GESTIONEMPLOYES_H

#include <QWidget>
#include <QList>
#include <QPointer>
#include "employe.h"

class QLineEdit;
class QComboBox;
class QLabel;
class QGridLayout;
class QPushButton;

class GestionEmployes : public QWidget
{
    Q_OBJECT
public:
    explicit GestionEmployes(QWidget *parent = nullptr);
    void actualiserStats();

    // Appele par MainWindow quand le lecteur RFID lit un badge. Si le formulaire
    // employe est ouvert, l'UID remplit le champ "Carte RFID" et la methode
    // retourne true (le badge n'est alors pas traite comme un passage).
    bool recevoirBadge(const QString &uid);

    // Recharge la liste et le panneau de detail (apres un passage de badge).
    void rafraichir();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void ajouterEmploye();
    void modifierEmploye();
    void supprimerEmploye();
    void basculerDisponibilite();
    void verifierAdequation();
    void verifierEquilibrage();
    void onFiltresChange();
    void ouvrirEvaluationEmployes();
    void ouvrirComposeurMail();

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
    QLabel *m_detailNom;
    QLabel *m_detailId;
    QLabel *m_detailStatut;
    QLabel *m_detailCin;
    QLabel *m_detailNaissance;
    QLabel *m_detailAdresse;
    QLabel *m_detailTel;
    QLabel *m_detailCourriel;
    QLabel *m_detailPoste;
    QLabel *m_detailService;
    QLabel *m_detailContrat;
    QLabel *m_detailDate;
    QLabel *m_detailSalaire;
    QLabel *m_detailCharge;
    QLabel *m_detailDispo;
    QLabel *m_detailCompetences;
    QLabel *m_detailCarte = nullptr;
    QLabel *m_detailEntree = nullptr;
    QLabel *m_detailSortie = nullptr;
    QLabel *m_detailHeures = nullptr;

    // Champ "Carte RFID" du formulaire ouvert (nul si aucun formulaire ouvert)
    QPointer<QLineEdit> m_champCarteActif;

    int m_idSelectionne = -1;

    // ---- Etat du schema Oracle du module (voir Connection::schemaEmployesOk) ----
    QPushButton *m_btnNouveau = nullptr;
    QPushButton *m_btnEvaluation = nullptr;
    QPushButton *m_btnMail = nullptr;
    QPushButton *m_btnStats = nullptr;
    QLabel *m_bandeauSchema = nullptr;
    bool m_schemaOk = true;

    // ---- Méthodes ----
    void construireUI();
    void appliquerEtatSchema();
    QWidget *construireHeader();
    QWidget *construireStatsPills();
    QWidget *construireBarreRecherche();
    QWidget *construireGrid();
    QWidget *construireDetailPanel();
    QWidget *creerCard(const Employe &e);

    void chargerEmployes(const QString &filtre = "", const QString &tri = "date",
                         const QString &poste = "Tous les postes",
                         const QString &statut = "Tous");
    void afficherCards(const QList<Employe> &liste);
    void afficherDetail(const Employe &e);
    void effacerDetail();
    void mettreAJourStats();
    bool ouvrirDialog(Employe &e, bool modification);
};

#endif