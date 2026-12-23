#pragma once
#include <QList>
#include <QString>
#include "local.h"

namespace PdfReport {

// Fiche de travail pour l'agent de nettoyage :
// locaux a nettoyer dans l'ordre de passage (bloc operatoire, bloquants, par etage,
// isolement en dernier), protocole et duree par type, case "Fait", heure, remarque.
// Retourne false (et un message) en cas d'erreur.
bool generate(const QList<Local> &locaux, const QString &path, QString *error = nullptr);

}
