#include "oracleconnection.h"
#include "connection.h"
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSettings>
#include <QSqlError>
#include <QSqlRecord>
#include <QStandardPaths>

QString OracleConnection::defaultConfigPath() {
  return QStandardPaths::writableLocation(
             QStandardPaths::AppLocalDataLocation) +
         "/oracle.ini";
}
bool OracleConnection::configured() {
  QSettings s(defaultConfigPath(), QSettings::IniFormat);
  return s.value("oracle/enabled", false).toBool();
}
QSqlDatabase OracleConnection::database() {
  // The original Connection class owns Qt's default ODBC connection.
  // A closed Oracle handle may remain registered while a demo/test uses SQLite.
  return QSqlDatabase::contains("aniworld-services")
             ? QSqlDatabase::database("aniworld-services", false)
             : QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
}
bool OracleConnection::isOracle() { return database().driverName() == "QODBC"; }
bool OracleConnection::open(QSqlDatabase &db, QString *error,
                            const QString &configPath) {
  const QString path = configPath.isEmpty() ? defaultConfigPath() : configPath;
  QSettings s(path, QSettings::IniFormat);
  const auto bin = s.value("oracle/home").toString() + "/bin";
  qputenv("PATH", bin.toLocal8Bit() + ";" + qgetenv("PATH"));
  // Keep the teacher's connection.cpp/.h unchanged: only its three DB
  // parameters differ.
  Connection &connection = Connection::createInstance();
  const bool opened = connection.createConnection(path);
  db = QSqlDatabase::database(QSqlDatabase::defaultConnection, false);
  if (!opened) {
    *error = db.lastError().text();
    return false;
  }
  // Une table absente ne bloque que le module concerne : l'interface le signale.
  QStringList absentes;
  for (const QString &table : {QString("SERVICE"), QString("EMPLOYER"), QString("LOCAL"), QString("STOCK"), QString("MEDICAL")})
    if (!connection.tableExiste(table))
      absentes << table;
  if (!absentes.isEmpty()) {
    *error = "Tables Oracle introuvables : " + absentes.join(", ") +
             ".\nLes modules correspondants ne pourront pas afficher leurs données.";
    return true;
  }
  error->clear();
  return true;
}
qint64 OracleConnection::insertedId(const QSqlQuery &query,
                                    const QString &table) {
  if (!isOracle())
    return query.lastInsertId().toLongLong();
  // Whitelist identifiers; CURRVAL is private to this session, unlike MAX(id).
  if (!QStringList{"services", "medical_records"}.contains(table))
    return 0;
  QSqlQuery id(OracleConnection::database());
  return (id.prepare("SELECT " + table + "_seq.CURRVAL FROM dual") &&
          id.exec()) &&
                 id.next()
             ? id.value(0).toLongLong()
             : 0;
}
bool OracleConnection::migrateLocal(const QString &, QString *error) {
  *error =
      "L’import de l’ancien modèle est désactivé dans le schéma à cinq tables.";
  return false;
}

QString OracleConnection::diagnostic(QString *error) {
  QSqlQuery query(OracleConnection::database());
  query.prepare("SELECT USER,SYS_CONTEXT('USERENV','CON_NAME') FROM dual");
  if (!query.exec() || !query.next()) {
    *error = query.lastError().text();
    return {};
  }
  QString report = "Connexion Qt QODBC : " + query.value(0).toString() + " / " +
                   query.value(1).toString() + "\n";
  for (const QString &table : {QString("SERVICE"), QString("EMPLOYER"), QString("MEDICAL"), QString("LOCAL"), QString("STOCK")}) {
    query.prepare("SELECT COUNT(*) FROM " + table);
    if (!query.exec() || !query.next()) {
      *error = query.lastError().text();
      return {};
    }
    report += table + " : " + query.value(0).toString() + "\n";
  }
  error->clear();
  return report;
}

int OracleConnection::nextId(const QString &sequence) {
  QSqlQuery q(database());
  if (q.prepare("SELECT " + sequence + ".NEXTVAL FROM dual") && q.exec() && q.next())
    return q.value(0).toInt();
  // Sequence absente de la base : prochain numero calcule (meme regle que les autres modules).
  if (sequence == "services_seq" &&
      q.exec("SELECT NVL(MAX(id_serv),0)+1 FROM service") && q.next())
    return q.value(0).toInt();
  return 0;
}

QString OracleConnection::source(const QString &vue) {
  struct Vue { const char *nom, *colonnes, *equivalent; };
  static const Vue vues[] = {
      {"services",
       "id,name,description,responsible,category,dateTime,status,duration,price,clientName,invoiceNumber,invoiceDate,invoice_status",
       "(SELECT s.id_serv AS id, s.ref_service AS name, s.prestation AS description, "
       "(SELECT MIN(e.prenom || ' ' || e.nom) FROM employer e WHERE e.id_serv = s.id_serv) AS responsible, "
       "s.categorie AS category, s.date_heur AS dateTime, s.statut AS status, s.duree AS duration, "
       "s.tarif AS price, s.proprietaire AS clientName, NULL AS invoiceNumber, NULL AS invoiceDate, "
       "NULL AS invoice_status FROM service s)"},
      {"employes", "id,nom,prenom,disponible,id_service",
       "(SELECT id_emp AS id, nom, prenom, disponible, id_serv AS id_service FROM employer)"},
      {"locaux", "id,name,out_of_service",
       "(SELECT id_local AS id, nom_local AS name, CASE WHEN etat = 'Hors service' THEN 1 ELSE 0 END AS out_of_service FROM local)"},
      {"stock_lots", "id_article,article,nom_article,category,lot,quantity,unit,threshold,expiry,id_local",
       "(SELECT id_article, ref_article AS article, nom_article, type_article AS category, lot, "
       "quantite_disp AS quantity, 'unités' AS unit, seuil_min AS threshold, date_echeance AS expiry, id_local FROM stock)"}};
  static QHash<QString, QString> memoire;
  if (!isOracle())
    return vue;
  if (memoire.contains(vue))
    return memoire.value(vue);
  for (const Vue &v : vues) {
    if (vue != v.nom)
      continue;
    QSqlQuery q(database());
    const bool presente = q.exec(QString("SELECT %1 FROM %2 WHERE 1=0").arg(v.colonnes, v.nom));
    return memoire[vue] = presente ? vue : QString::fromUtf8(v.equivalent);
  }
  return vue;
}

QString OracleConnection::friendlyError(const QString &s) {
  if (s.contains("UQ_EMPLOYER_CIN"))return "Ce CIN appartient déjà à un autre employé.";
  if (s.contains("UQ_MEDICAL_ANIMAL"))return "Cet identifiant animal existe déjà.";
  if (s.contains("UQ_STOCK_ARTICLE"))return "Cette référence article existe déjà.";
  if (s.contains("20051"))
    return "Cet employé est déjà occupé sur ce créneau. Choisissez un autre "
           "horaire.";
  if (s.contains("20041"))
    return "La facture a déjà été émise. Ses informations sont conservées.";
  if (s.contains("FK_SERVICE_TEAM") || s.contains("FK_EMPLOYE_SERVICE"))
    return "Ce service est lié à des employés. Réaffectez-les à un autre service avant de le supprimer.";
  if (s.contains("02292"))
    return "Cet élément est encore utilisé. Réaffectez ses éléments liés avant "
           "suppression.";
  return s.section(QChar(0), 0, 0);
}
