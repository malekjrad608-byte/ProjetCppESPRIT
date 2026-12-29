#include "healthwatch.h"

#include <QSettings>
#include <QMap>
#include <QSet>
#include <algorithm>
#include <utility>

namespace {

QString normaliser(const QString &texte)
{
    QString s = texte.toLower();
    const QString from = QString::fromUtf8("éèêëàâäîïôöûùüç");
    const QString to = QStringLiteral("eeeeaaaiioouuuc");
    for (int i = 0; i < from.size(); ++i)
        s.replace(from[i], to[i]);
    for (QChar &c : s)
        if (!c.isLetterOrNumber())
            c = ' ';
    return s.simplified();
}

// vrai si un mot du texte commence par 'mot' (évite "tique" dans "antibiotique", "gale" dans "égale")
bool contientMot(const QStringList &mots, const QString &mot)
{
    for (const QString &m : mots)
        if (m.startsWith(mot))
            return true;
    return false;
}

// Diagnostics qui ne relèvent pas d'une maladie à surveiller
bool aIgnorer(const QString &norm)
{
    static const QStringList phrases = { "bonne sante", "rien a signaler", "pas de probleme" };
    for (const QString &p : phrases)
        if (norm.contains(p))
            return true;
    static const QStringList ignores = { "controle", "routine", "vaccin", "bilan", "suivi", "toilett",
                                         "castration", "sterilisation", "check", "preventif",
                                         "aucun", "normal" };
    const QStringList mots = norm.split(' ', Qt::SkipEmptyParts);
    for (const QString &k : ignores)
        if (contientMot(mots, k))
            return true;
    return false;
}

struct Famille { QStringList mots; QString libelle; };

// Regroupe les écritures différentes d'une même maladie ("gastro enterite", "Gastro-entérite", "diarrhée"...).
// Retourne true si le diagnostic appartient à une famille connue.
bool classer(const QString &diagnostic, QString &cle, QString &libelle)
{
    static const QList<Famille> familles = {
        { { "gastr", "diarrh", "vomis", "enterite" }, "Gastro-entérite" },
        { { "otite" }, "Otite" },
        { { "dermat", "gale", "teigne", "mycose", "eczema" }, "Dermatite / affection cutanée" },
        { { "respir", "toux", "rhume", "bronch", "coryza", "pneumon" }, "Infection respiratoire" },
        { { "parasit", "verm", "puce", "tique" }, "Parasitose" },
        { { "conjonct" }, "Conjonctivite" },
        { { "parvo" }, "Parvovirose" },
        { { "leptospir" }, "Leptospirose" },
    };
    const QString norm = normaliser(diagnostic);
    const QStringList mots = norm.split(' ', Qt::SkipEmptyParts);
    for (const Famille &f : familles)
        for (const QString &m : f.mots)
            if (contientMot(mots, m)) {
                cle = f.libelle;
                libelle = f.libelle;
                return true;
            }
    // Maladie hors liste : "Grippe", "grippe canine" et "Grippes" donnent la même clé.
    static const QSet<QString> secondaires = { "de", "du", "des", "la", "le", "les", "un", "une", "a", "au", "l", "d",
        "canin", "canine", "felin", "feline", "chien", "chat", "aigu", "aigue", "leger", "legere", "severe", "grave",
        "simple", "debut", "suspicion" };
    QStringList utiles;
    for (QString m : mots) {
        if (m.size() > 4 && m.endsWith('s')) m.chop(1);
        if (!secondaires.contains(m) && !utiles.contains(m)) utiles << m;
    }
    cle = utiles.isEmpty() ? norm : utiles.join(' ');
    libelle = diagnostic.trimmed();
    return false;
}

struct Cas
{
    QDate date;
    QString idAnimal, nom, espece, traitement;
};

QString nomAnimal(const Cas &c) { return QString("%1 (%2)").arg(c.nom, c.idAnimal); }

// Traitements réellement saisis dans les dossiers concernés, regroupés : "Traitement — Rex (ANI-001), Luna (ANI-002)".
// Rien n'est inventé : si aucun dossier n'a de traitement, la liste reste vide.
QStringList traitementsDesCas(const QList<Cas> &cas)
{
    QStringList ordre;
    QMap<QString, QStringList> animauxParTraitement;
    for (const Cas &c : cas) {
        const QString t = c.traitement.simplified();
        if (t.isEmpty())
            continue;
        if (!animauxParTraitement.contains(t))
            ordre << t;
        QStringList &noms = animauxParTraitement[t];
        const QString n = nomAnimal(c);
        if (!noms.contains(n))
            noms << n;
    }
    QStringList out;
    for (const QString &t : std::as_const(ordre))
        out << QString("%1 — %2").arg(t, animauxParTraitement.value(t).join(", "));
    return out;
}

QString conseilRecidive()
{
    return "Réexaminer l'animal en cherchant une cause de fond (allergie, parasite, alimentation, maladie chronique). "
           "Envisager des examens complémentaires ou un changement de traitement. À valider par le vétérinaire.";
}
QString conseilFrequente()
{
    return "Plusieurs animaux ont eu cette maladie, sans être regroupés sur une courte période. "
           "Rechercher une cause commune et comparer l'efficacité des traitements déjà donnés. À valider par le vétérinaire.";
}
QString conseilFoyer()
{
    return "Possible maladie contagieuse : demander aux propriétaires d'isoler les animaux malades, désinfecter la salle "
           "et le matériel, vérifier l'état vaccinal des animaux et prévenir les propriétaires. À valider par le vétérinaire.";
}

// Regroupe les cas par maladie
QMap<QString, QList<Cas>> casParMaladie(const QVector<MedicalRecord> &records, const QDate &today, QMap<QString, QString> &libelles)
{
    QMap<QString, QList<Cas>> parMaladie;
    for (const MedicalRecord &r : records) {
        if (r.getDiagnostic().trimmed().isEmpty() || !r.getDateConsultation().isValid()
            || r.getDateConsultation() > today)
            continue;
        QString cle, libelle;
        const bool famille = classer(r.getDiagnostic(), cle, libelle);
        if (cle.isEmpty() || (!famille && aIgnorer(normaliser(r.getDiagnostic()))))    // diagnostic non pathologique : ignoré
            continue;
        libelles.insert(cle, libelle);
        // la référence est normalisée (espaces, majuscules) pour qu'"ani-001" et "ANI-001" soient le même animal
        parMaladie[cle].append({ r.getDateConsultation(),
                                 (r.getIdAnimal().trimmed().isEmpty() ? r.getIdDossier() : r.getIdAnimal()).trimmed().toUpper(),
                                 r.getNomAnimal(), r.getEspece(), r.getTraitement() });
    }
    return parMaladie;
}

// Blessures : comptées comme les maladies, mais jamais annoncées comme un foyer contagieux
bool nonContagieux(const QString &libelle)
{
    const QStringList mots = normaliser(libelle).split(' ', Qt::SkipEmptyParts);
    for (const QString &k : { QString("plaie"), QString("blessure"), QString("fracture"), QString("morsure") })
        if (contientMot(mots, k))
            return true;
    return false;
}

QSet<QString> animauxDistincts(const QList<Cas> &cas)
{
    QSet<QString> ids;
    for (const Cas &c : cas)
        ids.insert(c.idAnimal);
    return ids;
}

} // namespace

QStringList HealthWatch::maladiesSuivies(const QVector<MedicalRecord> &records, const QDate &today)
{
    QMap<QString, QString> libelles;
    const QMap<QString, QList<Cas>> parMaladie = casParMaladie(records, today, libelles);
    QList<std::pair<int, QString>> lignes;
    for (auto it = parMaladie.cbegin(); it != parMaladie.cend(); ++it)
        lignes.append({ int(animauxDistincts(it.value()).size()), libelles.value(it.key()) });
    std::stable_sort(lignes.begin(), lignes.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
    QStringList out;
    for (const auto &l : std::as_const(lignes))
        out << QString("%1 : %2 %3").arg(l.second).arg(l.first).arg(l.first > 1 ? "animaux" : "animal");
    return out;
}

QStringList HealthWatch::bilan(const QVector<MedicalRecord> &records, const QDate &today)
{
    int sansDiagnostic = 0, sansDate = 0, futurs = 0;
    QStringList nonMaladies;
    for (const MedicalRecord &r : records) {
        QString cle, libelle;
        if (r.getDiagnostic().trimmed().isEmpty()) ++sansDiagnostic;
        else if (!r.getDateConsultation().isValid()) ++sansDate;
        else if (r.getDateConsultation() > today) ++futurs;
        else if (!classer(r.getDiagnostic(), cle, libelle) && (cle.isEmpty() || aIgnorer(normaliser(r.getDiagnostic())))) {
            if (!nonMaladies.contains(libelle)) nonMaladies << libelle;
        }
    }
    QStringList out;
    out << QString("Dossiers lus : %1").arg(records.size());
    if (sansDiagnostic) out << QString("Sans diagnostic : %1").arg(sansDiagnostic);
    if (sansDate) out << QString("Sans date de consultation : %1").arg(sansDate);
    if (futurs) out << QString("Date de consultation future : %1").arg(futurs);
    if (!nonMaladies.isEmpty()) out << "Diagnostics qui ne sont pas des maladies : " + nonMaladies.join(", ");
    return out;
}

QList<HealthAlert> HealthWatch::analyser(const QVector<MedicalRecord> &records, const QDate &today)
{
    // 1) regrouper les cas par maladie
    QMap<QString, QString> libelles;
    QMap<QString, QList<Cas>> parMaladie = casParMaladie(records, today, libelles);

    QList<HealthAlert> alertes;

    for (auto it = parMaladie.begin(); it != parMaladie.end(); ++it) {
        QList<Cas> cas = it.value();
        std::sort(cas.begin(), cas.end(), [](const Cas &a, const Cas &b) { return a.date < b.date; });
        const QString &cle = it.key();
        const QString libelle = libelles.value(cle);

        // 2) récidive : même animal, même maladie
        QMap<QString, QList<Cas>> parAnimal;
        for (const Cas &c : cas)
            parAnimal[c.idAnimal].append(c);
        for (auto a = parAnimal.begin(); a != parAnimal.end(); ++a) {
            const QList<Cas> &liste = a.value();
            QSet<QDate> jours;                               // plusieurs dossiers le même jour = un seul passage
            QList<QDate> dates;
            for (const Cas &c : liste)
                if (c.date.daysTo(today) >= 0 && c.date.daysTo(today) <= kRecidiveJours && !jours.contains(c.date)) {
                    jours.insert(c.date);
                    dates.append(c.date);
                }
            if (dates.size() < kRecidiveMin)
                continue;
            std::sort(dates.begin(), dates.end());
            const QDate derniere = dates.last();

            HealthAlert al;
            al.type = HealthAlert::Recidive;
            al.level = dates.size() >= 3 ? HealthAlert::Eleve : HealthAlert::Attention;
            al.cle = QString("R|%1|%2|%3|%4").arg(cle, a.key(), derniere.toString(Qt::ISODate)).arg(dates.size());
            al.diagnostic = libelle;
            al.animaux << nomAnimal(liste.last());
            al.idAnimaux << a.key();
            al.especes << liste.last().espece;
            al.dates = dates;
            al.resume = QString("Récidive : %1 — %2 (%3 cas en %4 jour(s))")
                            .arg(liste.last().nom, libelle).arg(dates.size())
                            .arg(int(dates.first().daysTo(derniere)) + 1);
            al.conseil = conseilRecidive();
            al.traitements = traitementsDesCas(liste);
            alertes.append(al);
        }

        // 3) foyer possible : plusieurs animaux différents sur une courte période
        QList<Cas> meilleure;
        QSet<QString> meilleursAnimaux;
        for (int i = 0; i < cas.size(); ++i) {
            if (cas[i].date.daysTo(today) > kActifJours)     // un ancien foyer plus grand ne doit pas masquer un foyer récent
                continue;
            QList<Cas> fenetre;
            QSet<QString> animaux;
            for (const Cas &c : cas)
                if (c.date <= cas[i].date && c.date.daysTo(cas[i].date) <= kFoyerJours) {
                    fenetre.append(c);
                    animaux.insert(c.idAnimal);
                }
            if (animaux.size() > meilleursAnimaux.size()
                || (animaux.size() == meilleursAnimaux.size() && !fenetre.isEmpty()
                    && (meilleure.isEmpty() || fenetre.last().date > meilleure.last().date))) {
                meilleure = fenetre;
                meilleursAnimaux = animaux;
            }
        }
        // sinon, maladie fréquente : 3 animaux ou plus, consultations plus espacées
        const bool foyer = meilleursAnimaux.size() >= kFoyerMin && !nonContagieux(libelle);
        if (!foyer) {
            meilleure = cas;
            meilleursAnimaux = animauxDistincts(meilleure);
        }
        if (meilleursAnimaux.size() >= kFoyerMin) {
            HealthAlert al;
            al.type = foyer ? HealthAlert::Foyer : HealthAlert::Frequente;
            al.level = foyer && meilleursAnimaux.size() >= kFoyerEleve ? HealthAlert::Eleve : HealthAlert::Attention;
            al.diagnostic = libelle;
            QSet<QString> vus;
            QSet<QDate> jours;
            for (const Cas &c : meilleure) {
                if (!vus.contains(c.idAnimal)) {
                    vus.insert(c.idAnimal);
                    al.animaux << nomAnimal(c);
                    al.idAnimaux << c.idAnimal;
                    if (!al.especes.contains(c.espece))
                        al.especes << c.espece;
                }
                if (!jours.contains(c.date)) {
                    jours.insert(c.date);
                    al.dates.append(c.date);
                }
            }
            std::sort(al.dates.begin(), al.dates.end());
            al.cle = QString("%1|%2|%3|%4").arg(foyer ? "F" : "M", cle, meilleure.last().date.toString(Qt::ISODate)).arg(al.animaux.size());
            const int span = qMax(1, int(al.dates.first().daysTo(al.dates.last())) + 1);
            al.resume = QString("%1 : %2 — %3 animaux en %4 jour(s)")
                            .arg(foyer ? "Foyer possible" : "Maladie fréquente", libelle).arg(al.animaux.size()).arg(span);
            al.conseil = foyer ? conseilFoyer() : conseilFrequente();
            al.traitements = traitementsDesCas(meilleure);
            alertes.append(al);
        }
    }

    // les plus graves d'abord, puis les plus récentes
    std::sort(alertes.begin(), alertes.end(), [](const HealthAlert &a, const HealthAlert &b) {
        if (a.level != b.level) return a.level > b.level;
        if (a.type != b.type) {
            const auto rang = [](HealthAlert::Type t) { return t == HealthAlert::Foyer ? 0 : t == HealthAlert::Frequente ? 1 : 2; };
            return rang(a.type) < rang(b.type);
        }
        return a.dates.last() > b.dates.last();
    });
    return alertes;
}

QList<HealthAlert> HealthWatch::nonVues(const QList<HealthAlert> &alertes)
{
    QSettings s;
    const QStringList vues = s.value("veille/vues").toStringList();
    QList<HealthAlert> out;
    for (const HealthAlert &a : alertes)
        if (!vues.contains(a.cle))
            out.append(a);
    return out;
}

void HealthWatch::marquerVues(const QList<HealthAlert> &alertes)
{
    QSettings s;
    QStringList vues = s.value("veille/vues").toStringList();
    for (const HealthAlert &a : alertes)
        if (!vues.contains(a.cle))
            vues.append(a.cle);
    while (vues.size() > 300)           // garde la liste courte
        vues.removeFirst();
    s.setValue("veille/vues", vues);
}
