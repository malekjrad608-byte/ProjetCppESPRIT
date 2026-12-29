#include "pointage.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QList>
#include <QSaveFile>

namespace {
const char *const ENTETE = "\xEF\xBB\xBFID_EMP;Prenom;Nom;Poste;Entree;Sortie;Duree";
const char *const FORMAT = "dd/MM/yyyy HH:mm:ss";
const char *const SORTIE_OUBLIEE = "Non badgee";

// Colonnes de pointages.csv
enum Colonne { ID_EMP, PRENOM, NOM, POSTE, ENTREE, SORTIE, DUREE, NB_COLONNES };

struct Presence {
    int ligne = -1;          // position dans le fichier
    QDateTime entree;
    QDateTime sortie;
    bool ouverte = false;    // entree badgee, sortie pas encore
};

QDateTime lireDate(const QByteArray &texte)
{
    const QString t = QString::fromLatin1(texte).trimmed();
    // Excel supprime les secondes quand on enregistre le CSV.
    for (const char *format : {FORMAT, "dd/MM/yyyy HH:mm", "dd/MM/yyyy H:mm"}) {
        const QDateTime d = QDateTime::fromString(t, QString::fromLatin1(format));
        if (d.isValid())
            return d;
    }
    return QDateTime();
}

// Un texte ne doit pas casser la structure du CSV.
QByteArray champ(QString texte)
{
    for (const char c : {';', '"', '\r', '\n'})
        texte.replace(QLatin1Char(c), QLatin1Char(' '));
    return texte.trimmed().toUtf8();
}

QByteArray dureeCsv(qint64 s)        // HH:MM:SS
{
    return QStringLiteral("%1:%2:%3")
        .arg(s / 3600, 2, 10, QLatin1Char('0'))
        .arg(s / 60 % 60, 2, 10, QLatin1Char('0'))
        .arg(s % 60, 2, 10, QLatin1Char('0')).toLatin1();
}

// Les lignes sont gardees telles quelles : seule celle qui change est reecrite.
bool lireLignes(QList<QByteArray> &lignes, QString *erreur)
{
    QFile fichier(Pointage::cheminFichier());
    if (!fichier.exists()) {
        lignes = {QByteArray(ENTETE)};
        return true;
    }
    if (!fichier.open(QIODevice::ReadOnly)) {
        if (erreur) *erreur = fichier.errorString();
        return false;
    }
    while (!fichier.atEnd()) {
        QByteArray ligne = fichier.readLine();
        while (ligne.endsWith('\n') || ligne.endsWith('\r'))
            ligne.chop(1);
        if (!ligne.isEmpty())
            lignes << ligne;
    }
    if (lignes.isEmpty())
        lignes << QByteArray(ENTETE);
    return true;
}

bool ecrireLignes(const QList<QByteArray> &lignes, QString *erreur)
{
    // QSaveFile : l'ancien fichier reste intact si l'ecriture echoue.
    QSaveFile fichier(Pointage::cheminFichier());
    if (fichier.open(QIODevice::WriteOnly)) {
        for (const QByteArray &ligne : lignes)
            fichier.write(ligne + "\r\n");
        if (fichier.commit())
            return true;
    }
    if (erreur) *erreur = fichier.errorString();
    return false;
}

QList<Presence> presencesDe(int idEmp, const QList<QByteArray> &lignes)
{
    QList<Presence> resultat;
    for (int i = 0; i < lignes.size(); ++i) {
        const QList<QByteArray> c = lignes.at(i).split(';');
        if (c.size() < NB_COLONNES || c.at(ID_EMP).trimmed().toInt() != idEmp)
            continue;
        Presence p;
        p.ligne = i;
        p.entree = lireDate(c.at(ENTREE));
        p.sortie = lireDate(c.at(SORTIE));
        p.ouverte = c.at(SORTIE).trimmed().isEmpty();
        if (p.entree.isValid())
            resultat << p;
    }
    return resultat;
}

// Une presence compte pour le jour de son entree (utile aux gardes de nuit).
qint64 totalJour(const QList<Presence> &presences, const QDate &jour)
{
    qint64 total = 0;
    for (const Presence &p : presences)
        if (p.sortie.isValid() && p.entree.date() == jour)
            total += qMax<qint64>(0, p.entree.secsTo(p.sortie));
    return total;
}

bool tropAncienne(const Presence &p, const QDateTime &maintenant)
{
    return p.entree.secsTo(maintenant) > Pointage::PRESENCE_MAX_HEURES * 3600;
}
}

QString Pointage::cheminFichier()
{
    return QCoreApplication::applicationDirPath() + QLatin1String("/pointages.csv");
}

QString Pointage::formaterDuree(qint64 s)
{
    if (s < 60)
        return QStringLiteral("%1 s").arg(s);
    return QStringLiteral("%1 h %2 min").arg(s / 3600).arg(s / 60 % 60, 2, 10, QLatin1Char('0'));
}

bool Pointage::enregistrerPassage(int idEmp, const QString &prenom, const QString &nom,
                                  const QString &poste, Resultat *resultat,
                                  QString *erreur, const QDateTime &maintenant)
{
    QList<QByteArray> lignes;
    if (!lireLignes(lignes, erreur))
        return false;

    Resultat r;
    const QByteArray heure = maintenant.toString(QString::fromLatin1(FORMAT)).toLatin1();
    QList<Presence> presences = presencesDe(idEmp, lignes);

    if (!presences.isEmpty()) {
        Presence &derniere = presences.last();
        const QDateTime dernierPassage = derniere.sortie.isValid() ? derniere.sortie : derniere.entree;
        const qint64 ecart = dernierPassage.secsTo(maintenant);
        if (ecart >= 0 && ecart < ANTI_DOUBLE_SECONDES) {
            r.type = Type::Ignore;
            if (resultat) *resultat = r;
            return true;
        }

        if (derniere.ouverte) {
            QList<QByteArray> c = lignes.at(derniere.ligne).split(';');
            if (tropAncienne(derniere, maintenant)) {
                // Sortie jamais badgee : on ne devine pas les heures.
                c[SORTIE] = SORTIE_OUBLIEE;
                r.entreeOubliee = derniere.entree;
            } else {
                r.type = Type::Sortie;
                r.entree = derniere.entree;
                r.sortie = maintenant;
                r.dureeSecondes = qMax<qint64>(0, derniere.entree.secsTo(maintenant));
                c[SORTIE] = heure;
                c[DUREE] = dureeCsv(r.dureeSecondes);
                derniere.sortie = maintenant;
            }
            lignes[derniere.ligne] = c.join(';');
        }
    }

    if (r.type == Type::Entree) {
        r.entree = maintenant;
        const QList<QByteArray> c = {QByteArray::number(idEmp), champ(prenom), champ(nom),
                                     champ(poste), heure, QByteArray(), QByteArray()};
        lignes << c.join(';');
    }
    r.totalJourSecondes = totalJour(presences, r.entree.date());

    if (!ecrireLignes(lignes, erreur))
        return false;
    if (resultat) *resultat = r;
    return true;
}

Pointage::Etat Pointage::dernierEtat(int idEmp, const QDateTime &maintenant)
{
    Etat etat;
    QList<QByteArray> lignes;
    if (!lireLignes(lignes, nullptr))
        return etat;
    const QList<Presence> presences = presencesDe(idEmp, lignes);
    if (presences.isEmpty())
        return etat;

    const Presence &derniere = presences.last();
    etat.entree = derniere.entree;
    etat.sortie = derniere.sortie;
    etat.totalJourSecondes = totalJour(presences, maintenant.date());
    if (derniere.ouverte && !tropAncienne(derniere, maintenant))
        etat.totalJourSecondes += qMax<qint64>(0, derniere.entree.secsTo(maintenant));
    return etat;
}
