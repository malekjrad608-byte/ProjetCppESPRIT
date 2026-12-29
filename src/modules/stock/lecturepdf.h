#pragma once
#include <QStringList>

// Lecture du texte d'une facture PDF dans un processus separe : un PDF abime
// ne peut pas fermer l'application (voir extractPdfText dans inventoryfeatures.cpp).
namespace LecturePdf {
bool demandee(const QStringList &arguments);
int executer(const QStringList &arguments);   // texte UTF-8 sur la sortie standard, 0 si reussi
}
