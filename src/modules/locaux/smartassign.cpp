#include "smartassign.h"

#include <algorithm>

namespace SmartAssign {

QStringList species()
{
    return { "Chien", "Chat", "Lapin / NAC", "Oiseau" };
}

QStringList needs()
{
    return { "Consultation générale", "Consultation dentaire", "Consultation ophtalmologie",
             "Chirurgie", "Hospitalisation / post-op", "Soins intensifs",
             "Analyses (laboratoire)", "Radio / échographie", "Pension / garde",
             "Maladie contagieuse (isolement)" };
}

QString typeForNeed(const QString &need)
{
    if (need.startsWith("Consultation")) return QStringLiteral("Consultation");
    if (need == "Chirurgie")             return QStringLiteral("Chirurgie");
    if (need.startsWith("Hospitalisation") || need == "Soins intensifs")
        return QStringLiteral("Hospitalisation");
    if (need.startsWith("Analyses"))     return QStringLiteral("Laboratoire");
    if (need.startsWith("Radio"))        return QStringLiteral("Imagerie");
    if (need.startsWith("Pension"))      return QStringLiteral("Pension");
    if (need.startsWith("Maladie"))      return QStringLiteral("Isolement");
    return QStringLiteral("Consultation");
}

bool isContagious(const AssignQuery &q)
{
    return q.contagious || q.need.startsWith("Maladie");
}

namespace {

bool has(const QString &text, const char *word)
{
    return text.contains(QString::fromUtf8(word), Qt::CaseInsensitive);
}

// types ou la derniere place est gardee pour une urgence
bool reserveType(const QString &type)
{
    return type == "Chirurgie" || type == "Hospitalisation";
}

int freePlaces(const Local &l)
{
    return l.peutRecevoirAnimal() ? l.getCapacity() - l.getOccupancy() : 0;
}

// note de base liee a la specialite / a l'espece (reprend les regles d'origine)
void specialtyScore(const Local &l, const AssignQuery &q, int &score, AssignSuggestion &s)
{
    const QString sp = l.getSpecialty();
    if (q.need == "Consultation générale") {
        if (has(sp, "général")) {
            score += 25;
            s.reasons << QStringLiteral("Spécialité : %1").arg(sp);
        }
    } else if (q.need == "Consultation dentaire") {
        if (has(sp, "dent")) {
            score += 35;
            s.reasons << QStringLiteral("Spécialité : %1").arg(sp);
        } else {
            score -= 20;
            s.warnings << QStringLiteral("Pas équipé pour le dentaire");
        }
    } else if (q.need == "Consultation ophtalmologie") {
        if (has(sp, "ophtalmo")) {
            score += 35;
            s.reasons << QStringLiteral("Spécialité : %1").arg(sp);
        } else {
            score -= 20;
            s.warnings << QStringLiteral("Pas équipé pour l'ophtalmologie");
        }
    } else if (q.need == "Soins intensifs") {
        if (has(sp, "intensif")) {
            score += 35;
            s.reasons << QStringLiteral("Soins intensifs");
        } else {
            score -= 10;
        }
    } else if (q.need == "Hospitalisation / post-op") {
        if (has(sp, "post-op")) {
            score += 20;
            s.reasons << QStringLiteral("Soins post-opératoires");
        }
    } else if (q.need == "Pension / garde") {
        const bool dog = has(sp, "chien");
        const bool cat = has(sp, "chat");
        if (q.species == "Chien" && dog) {
            score += 35;
            s.reasons << QStringLiteral("Dédiée aux chiens");
        } else if (q.species == "Chat" && cat) {
            score += 35;
            s.reasons << QStringLiteral("Dédiée aux chats");
        } else if (dog || cat) {
            score -= 30;
            s.warnings << QStringLiteral("Local dédié à d'autres animaux");
        } else {
            s.warnings << QStringLiteral("Pas de local dédié à cette espèce");
        }
    }
}

AssignSuggestion baseSuggestion(const Local &l)
{
    AssignSuggestion s;
    s.localId = l.getId();
    s.name = l.getName();
    s.type = l.getType();
    s.floorText = l.floorText();
    return s;
}

} // namespace

AssignResult analyse(const QList<Local> &all, const AssignQuery &q, int maxResults)
{
    AssignResult res;
    const bool contagious = isContagious(q);

    // ---- regle 1 : contagieux -> Isolement obligatoire (et seulement eux)
    res.targetType = contagious ? QStringLiteral("Isolement") : typeForNeed(q.need);
    const QString type = res.targetType;

    // places libres de ce type dans TOUTE la clinique (pour la regle 2)
    int freeOfType = 0;
    for (const Local &l : all)
        if (l.getType() == type)
            freeOfType += freePlaces(l);

    // charge moyenne des locaux candidats (pour la regle 3)
    int candidates = 0;
    qreal loadSum = 0;
    for (const Local &l : all) {
        if (l.getType() != type || !l.peutRecevoirAnimal())
            continue;
        ++candidates;
        loadSum += qreal(l.getOccupancy()) / l.getCapacity();
    }
    const qreal avgLoad = candidates > 0 ? loadSum / candidates : 0;

    for (const Local &l : all) {
        if (l.getType() != type)
            continue;

        // ---- regle 4 : plan B, local du bon type mais a nettoyer
        if (l.getEtat() == Local::ANettoyer) {
            AssignSuggestion s = baseSuggestion(l);
            s.cleaningMinutes = l.dureeNettoyage();
            s.score = 60;
            s.reasons << QStringLiteral("Libre après nettoyage (≈ %1 min)").arg(s.cleaningMinutes);
            res.afterCleaning.append(s);
            continue;
        }
        if (!l.peutRecevoirAnimal())     // hors service ou complet
            continue;

        // ---- regle 2 : derniere place gardee pour une urgence
        if (!q.urgent && reserveType(type) && freeOfType <= 1) {
            res.reserved << l.getName();
            continue;
        }

        AssignSuggestion s = baseSuggestion(l);
        int score = 50;

        if (contagious)
            s.reasons << QStringLiteral("Animal contagieux : isolement obligatoire");

        // un local vide et propre est prefere
        if (l.getEtat() == Local::Disponible) {
            score += 15;
            s.reasons << QStringLiteral("Local propre et vide");
        }

        // ---- regle 3 : equilibrage, le moins charge gagne
        const qreal load = qreal(l.getOccupancy()) / l.getCapacity();
        score += qRound(20 * (1.0 - load));
        if (l.getCapacity() > 1) {
            const int left = l.getCapacity() - l.getOccupancy();
            if (candidates > 1 && load < avgLoad)
                s.reasons << QStringLiteral("Moins chargé (%1 %), %2 place(s) libre(s)")
                                 .arg(qRound(load * 100)).arg(left);
            else
                s.reasons << QStringLiteral("%1 place(s) libre(s)").arg(left);
            if (load >= 0.75)
                s.warnings << QStringLiteral("Local déjà chargé (%1 %)").arg(qRound(load * 100));
        }

        specialtyScore(l, q, score, s);

        // urgence : acces rapide
        if (q.urgent && l.getFloor() == 0) {
            score += 10;
            s.reasons << QStringLiteral("Accès rapide (rez-de-chaussée)");
        }

        s.score = qBound(0, score, 100);
        res.suggestions.append(s);
    }

    auto byScore = [](const AssignSuggestion &a, const AssignSuggestion &b) { return a.score > b.score; };
    std::stable_sort(res.suggestions.begin(), res.suggestions.end(), byScore);
    if (res.suggestions.size() > maxResults)
        res.suggestions = res.suggestions.mid(0, maxResults);

    // plan B : le nettoyage le plus court d'abord
    std::stable_sort(res.afterCleaning.begin(), res.afterCleaning.end(),
                     [](const AssignSuggestion &a, const AssignSuggestion &b) {
                         return a.cleaningMinutes < b.cleaningMinutes;
                     });

    // explication quand aucun local libre n'est propose
    if (res.suggestions.isEmpty()) {
        int rooms = 0, oos = 0;
        for (const Local &l : all) {
            if (l.getType() != type)
                continue;
            ++rooms;
            if (l.getOutOfService())
                ++oos;
        }
        if (rooms == 0)
            res.none = QStringLiteral("Aucun local de type « %1 » n'existe dans la clinique.").arg(type);
        else if (!res.reserved.isEmpty())
            res.none = QStringLiteral("La dernière place « %1 » est gardée pour une urgence. "
                                      "Coche « Urgence » si l'état de l'animal le demande.").arg(type);
        else if (oos == rooms)
            res.none = QStringLiteral("Tous les locaux « %1 » sont hors service.").arg(type);
        else if (!res.afterCleaning.isEmpty())
            res.none = QStringLiteral("Aucun local « %1 » libre maintenant, mais un local peut être libéré par un nettoyage.").arg(type);
        else
            res.none = QStringLiteral("Tous les locaux « %1 » sont complets.").arg(type);
    }
    return res;
}

} // namespace SmartAssign
