#ifndef COLDCHAIN_H
#define COLDCHAIN_H

#include <QObject>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

class QTimer;

#ifdef HAVE_SERIALPORT
class QSerialPort;
#endif

// ---------------------------------------------------------------------------
//  Chaîne du froid des vaccins : l'Arduino mesure la température du frigo et l'envoie à l'application
//  (lignes "T:5.2", "B:SIL", "P:1"). C'est CETTE classe (Qt) qui décide : hors de 2-8 °C = danger.
//  Elle renvoie ses ordres à l'Arduino ("A" alerte, "N" normal, "S" silence, "L:texte" afficheur).
//
//  - Sans carte branchée, le mode « simulation » permet de démontrer le scénario ; il est toujours indiqué
//    comme simulation dans l'interface (jamais présenté comme une vraie mesure).
//  - Enregistrement Oracle : colonne TEMPERATURE (FLOAT) de la table MEDICAL.
//    Toutes les 4 secondes : UPDATE MEDICAL SET TEMPERATURE = <dernière mesure>
//    WHERE ID_DOSSIER = <dossier sélectionné> (sinon le dernier dossier).
//    La nouvelle valeur remplace l'ancienne : aucune ligne n'est ajoutée.
//  - L'Arduino est connecté automatiquement dès qu'il est branché en USB.
//  - Une température hors plage ne rend pas les vaccins inutilisables automatiquement : le vétérinaire doit vérifier
//    leur état selon les consignes du fabricant.
// ---------------------------------------------------------------------------
struct FridgeReading
{
    QDateTime date;
    double temperature = 0;
    QString etat;          // "Normal" ou "Danger"
    bool porteOuverte = false;
    QString source;        // "Arduino COM3" ou "Simulation"
};

class ColdChain : public QObject
{
    Q_OBJECT
public:
    enum Etat { Inconnu, Normal, Danger };
    static constexpr double kMin = 2.0;     // °C
    static constexpr double kMax = 8.0;     // °C

    static ColdChain *instance();

    // Port série
    static bool serialDisponible();                     // module Qt SerialPort présent à la compilation
    static QStringList ports();                         // ex. COM3, COM4
    bool connecter(const QString &portCapteur, const QString &portAlarme, QString *erreur = nullptr);
    void deconnecter();
    bool connecte() const;

    // Démonstration sans matériel (clairement signalée comme simulation)
    void simuler(double temperature);
    void simulerPorte(bool ouverte);
    bool enSimulation() const { return m_simulation; }

    void silence();                                     // coupe le buzzer (ordre "S")

    Etat etat() const { return m_etat; }
    bool horsPlage() const { return m_etat == Danger; }
    double temperature() const { return m_temperature; }
    QDateTime derniereLecture() const { return m_derniere; }
    bool porteOuverte() const { return m_porte; }
    bool silencieux() const { return m_silence; }
    QString source() const { return m_source; }
    QString erreur() const { return m_erreur; }
    QList<FridgeReading> historique() const { return m_historique; }

    QString badge() const;                              // "Frigo vaccins : 5,2 °C" (court)
    QString messageAlerte() const;                      // texte pour Rappels / Veille (vide si tout va bien)

    // Oracle (facultatif)
    bool oracleActif() const { return m_oracle; }
    void verifierOracle();                              // re-teste la présence de la table
    QString erreurOracle() const { return m_erreurOracle; }
    int nbEnregistres() const { return m_nbEnregistres; }
    void setDossier(const QString &idDossier) { m_dossier = idDossier; }   // dossier sélectionné ("MED-012")
    qlonglong dernierDossierEnregistre() const { return m_dernierDossier; }

signals:
    void changed();
    void alerte(bool actif);

private:
    explicit ColdChain(QObject *parent = nullptr);
    void traiterLigne(const QString &ligne, const QString &source);
    void nouvelleMesure(double t, const QString &source);
    void envoyer(const QString &ordre);
    void toutesLes4Secondes();          // connexion auto + UPDATE MEDICAL.TEMPERATURE
    void connexionAuto();
    void enregistrer();
    void lireDonnees();

    Etat m_etat = Inconnu;
    double m_temperature = 0;
    QDateTime m_derniere;
    bool m_porte = false;
    bool m_silence = false;
    bool m_simulation = false;
    QString m_source;
    QString m_erreur;
    QList<FridgeReading> m_historique;

    bool m_oracle = false;
    QString m_erreurOracle;
    int m_nbEnregistres = 0;
    QString m_dossier;                // dossier sélectionné dans l'application
    qlonglong m_dernierDossier = 0;   // ID_DOSSIER mis à jour la dernière fois
    QTimer *m_timer = nullptr;        // 4 secondes

#ifdef HAVE_SERIALPORT
    QSerialPort *m_in = nullptr;
    QSerialPort *m_out = nullptr;     // nullptr = on écrit sur le même port que le capteur
    QByteArray m_tampon;
#endif
};

#endif // COLDCHAIN_H
