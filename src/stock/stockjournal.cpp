#include "stockjournal.h"
#include "../database/oracleconnection.h"
#include <QStandardPaths>
#include <QDir>
#include <QSettings>
#include <QDate>
#include <QVariant>
#include <QTime>
#include <algorithm>
QString StockJournal::filePath() {
    const QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir+(OracleConnection::isOracle()?"/aniworld_features.ini":"/aniworld_features_demo.ini");
}
bool StockJournal::mouvement(int id,const QString &type,double quantity,const QString &reference,QString *error,const QString &article,const QString &unit) {
    QSettings settings(filePath(),QSettings::IniFormat);
    const int count=settings.beginReadArray("stockMovements");settings.endArray();
    settings.beginWriteArray("stockMovements",count+1);settings.setArrayIndex(count);
    settings.setValue("articleId",id);settings.setValue("type",type);settings.setValue("quantity",quantity);
    settings.setValue("date",QDate::currentDate().toString(Qt::ISODate));settings.setValue("dateTime",QDateTime::currentDateTime().toString(Qt::ISODate));
    settings.setValue("article",article);settings.setValue("unit",unit);settings.setValue("reference",reference);
    settings.endArray();settings.sync();
    if(settings.status()!=QSettings::NoError){*error="Stock enregistré ; le journal local n'a pas pu être écrit.";return false;}
    error->clear();return true;
}
QVector<StockMovement> StockJournal::mouvements(QString *error) {
    QSettings settings(filePath(),QSettings::IniFormat);
    QVector<StockMovement> result;
    const int count=settings.beginReadArray("stockMovements");
    for(int i=0;i<count;++i) {
        settings.setArrayIndex(i);
        StockMovement movement;
        movement.articleId=settings.value("articleId").toInt();
        movement.article=settings.value("article").toString();
        movement.type=settings.value("type").toString();
        movement.quantity=settings.value("quantity").toDouble();
        movement.unit=settings.value("unit").toString();
        movement.reference=settings.value("reference").toString();
        movement.dateTime=QDateTime::fromString(settings.value("dateTime").toString(),Qt::ISODate);
        if(!movement.dateTime.isValid()) movement.dateTime=QDateTime(QDate::fromString(settings.value("date").toString(),Qt::ISODate),QTime(0,0));
        result.append(movement);
    }
    settings.endArray();
    if(settings.status()!=QSettings::NoError) { if(error)*error=QStringLiteral("Impossible de lire le journal des mouvements."); return {}; }
    if(error) error->clear();
    std::sort(result.begin(),result.end(),[](const StockMovement &a,const StockMovement &b){return a.dateTime>b.dateTime;});
    return result;
}
