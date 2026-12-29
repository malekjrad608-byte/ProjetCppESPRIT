#ifndef INVENTORYFEATURES_H
#define INVENTORYFEATURES_H

#include <QVector>
#include <functional>
#include <QWidget>
#include "stockrecord.h"

class InventoryFeatures
{
public:
    struct Alert { StockRecord item; QString kind; QString details; };
    static QVector<Alert> activeAlerts(const QVector<StockRecord> &items);
    // Return true when invoice validation changed the stock and the main view should reload.
    static bool showPurchases(QWidget *parent, const QVector<StockRecord> &items, const QVector<StockLocation> &rooms);
    using DesktopNotification = std::function<void(const QString &)>;
    static void showAlerts(QWidget *parent, const QVector<StockRecord> &items, const DesktopNotification &notifyDesktop = {});
    static void showSmartReplenishment(QWidget *parent, const QVector<StockRecord> &items);
};

#endif // INVENTORYFEATURES_H
