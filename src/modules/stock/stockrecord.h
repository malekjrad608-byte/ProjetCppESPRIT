#pragma once
#include <QDate>
#include <QString>
#include <QVariant>
#include <QVector>
struct StockLocation {
  int id = 0;
  QString name, type;
  int floor = 0;
  QString serviceRef, contactName, email;
  QString label() const {
    return serviceRef.isEmpty() ? name : name + " (" + serviceRef + ")";
  }
};

class StockRecord {
public:
  StockRecord() = default;
  int idArticle=0;
  QString article;
  QString nomArticle;
  QString category;
  QString lot;
  int quantity = 0;
  QString unit;
  double lotWeightKg = 0;
  int threshold = 1;
  QDate expiry;
  int localId = 0;
  StockLocation location;
  QString locationLabel() const {
    if (!location.name.isEmpty()) return location.label();
    return localId > 0 ? QString("Local #%1").arg(localId) : QStringLiteral("Non affecté");
  }
  QString movementLabel() const {
    return article + (nomArticle.isEmpty() ? QString() : " — " + nomArticle) + " — " + lot + " — " + locationLabel();
  }
  static bool afficher(QVector<StockRecord> *items, qint64 *revision,
                       QString *error);
  static bool enregistrer(const QVector<StockRecord> &items, qint64 *revision,
                          QString *error);
  // Lecture/ecriture SQL propres a cette entite, avec revision de concurrence.
  using Rows = QVector<QVariantList>;
  static bool readRows(Rows *rows, qint64 *revision, QString *error);
  static bool saveRows(const Rows &rows, qint64 *revision, QString *error);

private:
  static bool loadRows(Rows *rows, QString *error);
  static qint64 rowsVersion(const Rows &rows);
};
