#pragma once
#include <QString>
#include <QVector>
#include <QDateTime>
struct StockMovement {
    int articleId = 0;
    QString article;
    QString type;
    double quantity = 0;
    QString unit;
    QString reference;
    QDateTime dateTime;
};
class StockJournal {
public:
    static QString filePath();
    static bool mouvement(int id,const QString &type,double quantity,const QString &reference,QString *error,
                          const QString &article = {},const QString &unit = {});
    static QVector<StockMovement> mouvements(QString *error = nullptr);
};
