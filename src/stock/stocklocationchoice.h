#pragma once
#include "stockrecord.h"
#include <QComboBox>

inline void populateStockLocations(QComboBox *box, const QVector<StockLocation> &rooms, int selected) {
    box->clear();
    box->addItem("Choisir un local", 0);
    for (const auto &room : rooms)
        box->addItem(QString("%1 — %2 (étage %3)").arg(room.label(), room.type).arg(room.floor), room.id);
    box->setCurrentIndex(qMax(0, box->findData(selected)));
}
