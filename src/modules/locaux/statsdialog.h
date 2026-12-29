#pragma once
#include <QDialog>
#include <QList>
#include "local.h"

// Fenetre "Statistiques des locaux" = aide a la decision pour le responsable :
// 4 tuiles (occupation, places libres, places bloquees, types satures),
// donut par etat, barres par service et par etage, recommandations automatiques.
// Le suivi du nettoyage n'est PAS ici : il est dans le rapport PDF.
class StatsDialog : public QDialog
{
public:
    explicit StatsDialog(const QList<Local> &locaux, QWidget *parent = nullptr);
};
