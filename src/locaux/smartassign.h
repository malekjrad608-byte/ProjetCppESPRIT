#pragma once
#include <QList>
#include <QString>
#include <QStringList>
#include "local.h"

// Affectation intelligente : propose le meilleur local pour un animal.
//
// Regles appliquees (comme un responsable de clinique) :
//  1. Contagieux  : un animal contagieux va UNIQUEMENT en Isolement,
//                   et l'Isolement n'accueille QUE des animaux contagieux.
//  2. Reserve     : en Chirurgie / Hospitalisation, la derniere place libre
//                   de la clinique est gardee pour une urgence.
//  3. Equilibrage : on prefere le local le moins charge du meme type.
//  4. Plan B      : si aucun local n'est libre, on propose les locaux
//                   "À nettoyer" du bon type (libres apres nettoyage).
struct AssignQuery
{
    QString species;        // Chien, Chat, ...
    QString need;           // "Consultation dentaire", "Chirurgie", ...
    bool urgent = false;
    bool contagious = false;
};

struct AssignSuggestion
{
    int localId = 0;
    QString name;
    QString type;
    QString floorText;
    int score = 0;               // 0..100
    QStringList reasons;         // points positifs
    QStringList warnings;        // points d'attention
    int cleaningMinutes = 0;     // > 0 : plan B, le local doit d'abord etre nettoye
};

struct AssignResult
{
    QString targetType;                  // type de local cherche
    QList<AssignSuggestion> suggestions; // les meilleurs locaux libres
    QList<AssignSuggestion> afterCleaning; // plan B : libres apres nettoyage
    QStringList reserved;                // locaux ecartes : derniere place gardee pour l'urgence
    QString none;                        // explication quand il n'y a rien
};

namespace SmartAssign {

QStringList species();
QStringList needs();
QString typeForNeed(const QString &need);
bool isContagious(const AssignQuery &q);   // case cochee ou besoin "Maladie contagieuse"

AssignResult analyse(const QList<Local> &locaux, const AssignQuery &q, int maxResults = 3);

} // namespace SmartAssign
