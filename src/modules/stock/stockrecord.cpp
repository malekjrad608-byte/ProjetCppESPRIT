#include "stockrecord.h"
#include "database/oracleconnection.h"
#include <QCryptographicHash>
#include <QMap>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
bool StockRecord::afficher(QVector<StockRecord> *items, qint64 *revision,
                           QString *error) {
  Rows rows;
  if (!readRows(&rows, revision, error))
    return false;
  items->clear();
  for (const auto &r : rows) {
    StockRecord item;
    item.idArticle=r.value(9).toInt();
    item.lotWeightKg = r.value(10).toDouble();
    item.lot = r[0].toString();
    item.article = r[1].toString();
    item.nomArticle = r.value(8, r[1]).toString();
    item.category = r[2].toString();
    item.quantity = r[3].toInt();
    item.unit = r[4].toString();
    item.threshold = r[5].toInt();
    item.expiry = QDate::fromString(r[6].toString(), Qt::ISODate);
    item.localId = r[7].toInt();
    items->append(item);
  }
  return true;
}
bool StockRecord::enregistrer(const QVector<StockRecord> &items,
                              qint64 *revision, QString *error) {
  Rows rows;
  QSet<QString> articles;
  for (const auto &r : items) {
    if ((!OracleConnection::isOracle() && r.lot.trimmed().isEmpty()) || r.article.trimmed().isEmpty() ||
        r.quantity < 0 || r.threshold < 0 || r.localId <= 0 ||
        !r.expiry.isValid() || articles.contains(r.article)) {
      *error = "Vérifiez le lot, la référence article unique, la quantité, le seuil, "
               "l’échéance et le local obligatoire.";
      return false;
    }
    articles.insert(r.article);
    rows.append({r.lot, r.article, r.category, r.quantity, r.unit, r.threshold,
                 r.expiry.toString(Qt::ISODate), r.localId, r.nomArticle.isEmpty() ? r.article : r.nomArticle, r.idArticle, r.lotWeightKg > 0 ? QVariant(r.lotWeightKg) : QVariant(QMetaType(QMetaType::Double))});
  }
  return saveRows(rows, revision, error);
}

static bool supportsLotWeight() {
    QSqlQuery query(OracleConnection::database());
    return query.exec("SELECT 1 FROM USER_TAB_COLUMNS WHERE TABLE_NAME='STOCK' AND COLUMN_NAME='POIDS_LOT'") && query.next();
}
// DATE_ECHEANCE de type DATE : conversion explicite du texte 'yyyy-MM-dd'
// (evite ORA-01861 selon le NLS_DATE_FORMAT du poste).
static QString dateParameter() {
    QSqlQuery query(OracleConnection::database());
    if (query.exec("SELECT data_type FROM user_tab_columns WHERE table_name='STOCK' AND column_name='DATE_ECHEANCE'") && query.next()) {
        const QString type = query.value(0).toString().toUpper();
        if (type.startsWith("DATE") || type.startsWith("TIMESTAMP")) return "TO_DATE(?,'YYYY-MM-DD')";
    }
    return "?";
}
bool StockRecord::loadRows(Rows *rows, QString *error) {
  QSqlQuery q(OracleConnection::database());
  auto fields = QStringList{"lot",  "article",   "category", "quantity",
                                  "unit", "threshold", "expiry",   "id_local", "nom_article", "id_article"};
  if (supportsLotWeight())
    fields << "(SELECT poids_lot FROM stock WHERE stock.id_article=stock_lots.id_article)";
  // Vue STOCK_LOTS ou, si elle n'existe pas dans la base, requete equivalente sur STOCK.
  if (!(q.prepare("SELECT " + fields.join(',') + " FROM " +
                  OracleConnection::source("stock_lots") + " stock_lots ORDER BY " + fields[0]) &&
        q.exec())) {
    *error = q.lastError().text();
    return false;
  }
  rows->clear();
  while (q.next()) {
    QVariantList row;
    for (int i = 0; i < fields.size(); ++i)
      row << q.value(i);
    *rows << row;
  }
  return true;
}
qint64 StockRecord::rowsVersion(const Rows &rows) {
  QMap<QString, QVariantList> ordered;
  for (const auto &row : rows)
    ordered.insert(row.value(9,row[1]).toString(), row);
  QByteArray bytes;
  for (const auto &row : ordered)
    for (const auto &value : row) {
      const auto s = value.toString().toUtf8();
      bytes += QByteArray::number(s.size()) + ':' + s;
    }
  const auto hash = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
  quint64 result = 0;
  for (int i = 0; i < 8; ++i)
    result = (result << 8) | quint8(hash[i]);
  return qint64((result & 0x7fffffffffffffffULL) | 1);
}
bool StockRecord::readRows(Rows *rows, qint64 *revision, QString *error) {
  if (!loadRows(rows, error))
    return false;
  *revision = rowsVersion(*rows);
  error->clear();
  return true;
}
bool StockRecord::saveRows(const Rows &input, qint64 *revision, QString *error) {
  Rows rows=input;
  auto db=OracleConnection::database();
  if(!db.transaction()){*error=db.lastError().text();return false;}
  auto fail=[&](QString msg){db.rollback();*error=OracleConnection::friendlyError(msg);return false;};
  QSqlQuery q(db);q.prepare("LOCK TABLE stock IN EXCLUSIVE MODE WAIT 5");
  if(!q.exec())return fail(q.lastError().text());
  Rows before;
  if(!loadRows(&before,error))return fail(*error);
  if(rowsVersion(before)!=*revision)return fail("Ces données ont été modifiées par une autre session. Actualisez avant de réessayer.");
  QMap<int,QVariantList> old;QMap<QString,int> articleIds;
  for(const auto &r:before){old.insert(r[9].toInt(),r);articleIds.insert(r[1].toString(),r[9].toInt());}
  QSet<int> kept;QSet<QString> articles;
  for(auto &r:rows){
    if(r.size()==8)r<<r[1];
    if(r.size()==9)r<<0;
    if((r.size()!=10 && r.size()!=11) || r[1].toString().trimmed().isEmpty() || r[7].toInt()<=0 || articles.contains(r[1].toString()))return fail("Référence article unique et local obligatoires.");
    articles.insert(r[1].toString());
    if(r[9].toInt()<=0 && articleIds.contains(r[1].toString()))r[9]=articleIds.value(r[1].toString());
    if(r[9].toInt()>0){if(!old.contains(r[9].toInt()) || kept.contains(r[9].toInt()))return fail("Article introuvable ou identifiant répété.");kept.insert(r[9].toInt());}
  }
  for(auto it=old.cbegin();it!=old.cend();++it)if(!kept.contains(it.key())){
    q.prepare("DELETE FROM stock WHERE id_article=?");q.addBindValue(it.key());if(!q.exec())return fail(q.lastError().text());
  }
  const bool hasWeight = supportsLotWeight();
  const QString date = dateParameter();
  for(const auto &r:rows){
    const bool writeWeight = r.size() == 11 && hasWeight;
    if (!hasWeight && r.value(10).toDouble() > 0)
        return fail("Appliquez la migration sql/stock/ajout_poids_lot.sql pour enregistrer le poids.");
    const bool update=r[9].toInt()>0;
    q.prepare(update
      ?"UPDATE stock SET ref_article=?,nom_article=?,lot=?,quantite_disp=?,type_article=?,seuil_min=?,date_echeance=" + date + ",id_local=?" + QString(writeWeight ? ",poids_lot=?" : "") + " WHERE id_article=?"
      :"INSERT INTO stock(ref_article,nom_article,lot,quantite_disp,type_article,seuil_min,date_echeance,id_local" + QString(writeWeight ? ",poids_lot" : "") + ") VALUES(?,?,?,?,?,?," + date + ",?" + QString(writeWeight ? ",?)" : ")"));
    for(int i:{1,8,0,3,2,5,6,7})q.addBindValue(r[i]);
    if(writeWeight) q.addBindValue(r[10]);
    if(update)q.addBindValue(r[9]);
    if(!q.exec()) {
      const QString message=q.lastError().text();
      // ID_ARTICLE non genere par Oracle (ORA-01400) : MAX+1, sans risque car la table est verrouillee.
      if(update || !message.contains("01400") || !message.contains("ID_ARTICLE"))return fail(message);
      if(!q.exec("SELECT NVL(MAX(id_article),0)+1 FROM stock") || !q.next())return fail(q.lastError().text());
      const int id=q.value(0).toInt();
      q.prepare("INSERT INTO stock(ref_article,nom_article,lot,quantite_disp,type_article,seuil_min,date_echeance,id_local,id_article"
        + QString(writeWeight ? ",poids_lot" : "") + ") VALUES(?,?,?,?,?,?," + date + ",?,?" + QString(writeWeight ? ",?)" : ")"));
      for(int i:{1,8,0,3,2,5,6,7})q.addBindValue(r[i]);
      q.addBindValue(id);
      if(writeWeight)q.addBindValue(r[10]);
      if(!q.exec())return fail(q.lastError().text());
    }
  }
  Rows saved;if(!loadRows(&saved,error))return fail(*error);
  if(!db.commit())return fail(db.lastError().text());
  *revision=rowsVersion(saved);error->clear();return true;
}
