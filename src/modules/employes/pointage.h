#ifndef POINTAGE_H
#define POINTAGE_H

#include <QDateTime>
#include <QString>

// Pointage des employes par badge RFID : heure d'entree, heure de sortie et
// duree travaillee. Donnees locales (pointages.csv, a cote de ANIWORLD.exe) :
// aucune table ni colonne Oracle n'est ajoutee.
//   1er passage  -> entree
//   2e passage   -> sortie + duree
//   3e passage   -> nouvelle entree (ex. retour de pause), etc.
class Pointage
{
public:
    enum class Type { Entree, Sortie, Ignore };

    struct Resultat {
        Type type = Type::Entree;
        QDateTime entree;
        QDateTime sortie;            // invalide tant que l'employe est present
        qint64 dureeSecondes = 0;    // cette presence (entree -> sortie)
        qint64 totalJourSecondes = 0; // toutes les presences terminees de la journee
        QDateTime entreeOubliee;     // valide si une ancienne sortie n'a jamais ete badgee
    };

    struct Etat {                    // dernier pointage d'un employe
        QDateTime entree;
        QDateTime sortie;
        qint64 totalJourSecondes = 0; // journee en cours, presence ouverte comprise
    };

    // Enregistre un passage. Retourne false (rien n'est modifie) si le fichier
    // est inaccessible, par exemple ouvert dans Excel.
    static bool enregistrerPassage(int idEmp, const QString &prenom, const QString &nom,
                                   const QString &poste, Resultat *resultat,
                                   QString *erreur = nullptr,
                                   const QDateTime &maintenant = QDateTime::currentDateTime());
    static Etat dernierEtat(int idEmp,
                            const QDateTime &maintenant = QDateTime::currentDateTime());

    static QString formaterDuree(qint64 secondes);   // "7 h 35 min"
    static QString cheminFichier();

    // Deux lectures du meme badge en moins de 5 s = une seule presentation.
    static constexpr int ANTI_DOUBLE_SECONDES = 5;
    // Au-dela, la sortie a ete oubliee : le passage suivant est une nouvelle entree.
    static constexpr int PRESENCE_MAX_HEURES = 16;
};

#endif // POINTAGE_H
