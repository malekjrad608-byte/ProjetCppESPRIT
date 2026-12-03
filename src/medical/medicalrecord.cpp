#include "medicalrecord.h"
#include "../models/modulesupplements.h"
#include <QJsonObject>
#include "../database/oracleconnection.h"
#include "../ui/invoice.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QVariant>
#include <cmath>

namespace {
QVariant nullableId(int id) {
  return id > 0 ? QVariant(id) : QVariant(QMetaType(QMetaType::Int));
}
bool fail(QString *error, const QString &message) {
  if (error)
    *error = message;
  return false;
}
QString number(qint64 id) {
  return QString("MED-%1").arg(id, 6, 10, QChar('0'));
}
bool oracleHasOwnerEmail() {
  QSqlQuery query(OracleConnection::database());
  return query.exec("SELECT 1 FROM USER_TAB_COLUMNS WHERE TABLE_NAME='MEDICAL' AND COLUMN_NAME='EMAIL'") && query.next();
}
QString clean(const QString &text) {
  return text.isNull() ? QStringLiteral("") : text.trimmed();
}
} // namespace

MedicalRecord::MedicalRecord() {
  animal.age = 0;
  medical.weight = 0.0;
}

MedicalRecord::MedicalRecord(const AnimalInfo &animalInfo,
                             const MedicalInfo &medicalInfo)
    : animal(animalInfo), medical(medicalInfo) {}

bool MedicalRecord::ajouter(QString *error) {
  if (storageId != 0) {
    if (error)
      *error = "Ce dossier existe déjà.";
    return false;
  }
  return enregistrer(*this, error);
}

QVector<MedicalRecord> MedicalRecord::afficher(QString *error) {
  QVector<MedicalRecord> result;
  const bool oracle = OracleConnection::isOracle();
  const bool sharedEmail = oracle && oracleHasOwnerEmail();
  const auto supplements = oracle ? ModuleSupplements::read("medical") : QJsonArray();
  QSqlQuery q(OracleConnection::database());
  if (!(q.prepare(
            OracleConnection::isOracle()
                ? "SELECT "
                  "id,animal_id,name,species,breed,age,sex,proprietaire,consultation_"
                  "date,reason,diagnosis,treatment,vaccinations,allergies,"
                  "weight,observations,vaccination_status,0,0,id_employe, "
                  "(SELECT telephone FROM medical WHERE id_doss=medical_records.id), " +
            (sharedEmail ? QString("(SELECT email FROM medical WHERE id_doss=medical_records.id)") : QString("NULL")) + " FROM "
                  "medical_records ORDER BY consultation_date DESC,id DESC"
                : "SELECT "
                  "id,animal_id,name,species,breed,age,sex,owner,consultation_"
                  "date,reason,diagnosis,treatment,vaccinations,allergies,"
                  "weight,observations,vaccination_status,id_local,id_service,"
                  "0,telephone,email FROM medical_records ORDER BY consultation_date DESC,id "
                  "DESC") &&
        q.exec())) {
    fail(error, q.lastError().text());
    return result;
  }
  while (q.next()) {
    MedicalRecord r;
    r.storageId = q.value(0).toLongLong();
    r.medical.recordId = number(r.storageId);
    r.animal.animalId = q.value(1).toString();
    r.animal.name = q.value(2).toString();
    r.animal.species = q.value(3).toString();
    r.animal.breed = q.value(4).toString();
    r.animal.age = q.value(5).toInt();
    r.animal.sex = q.value(6).toString();
    r.animal.owner = q.value(7).toString();
    r.medical.consultationDate =
        QDate::fromString(q.value(8).toString(), Qt::ISODate);
    r.medical.reason = q.value(9).toString();
    r.medical.diagnosis = q.value(10).toString();
    r.medical.treatment = q.value(11).toString();
    r.medical.vaccinations = q.value(12).toString();
    r.medical.allergies = q.value(13).toString();
    r.medical.weight = q.value(14).toDouble();
    r.medical.observations = q.value(15).toString();
    r.medical.vaccinationStatus = q.value(16).toString();
    r.medical.localId = q.value(17).toInt();
    r.medical.serviceId = q.value(18).toInt();
    r.medical.employeeId = q.value(19).toInt();
    r.setTelephone(q.value(20).toString());
    r.setEmail(q.value(21).toString());
    for(const auto &v:supplements) {
      const auto o=v.toObject();
      if(o["id"].toString()==QString::number(r.storageId) && o["animal"].toString()==r.animal.animalId) {
        if (!sharedEmail) r.setEmail(o["email"].toString());
        r.medical.treatment=o["treatment"].toString();r.medical.vaccinations=o["vaccinations"].toString();
        r.medical.allergies=o["allergies"].toString();
        // Older dossiers stored their weight locally before MEDICAL.POIDS existed.
        if (q.value(14).isNull())
          r.medical.weight = o["weight"].toDouble();
        r.medical.observations=o["observations"].toString();r.medical.vaccinationStatus=o["status"].toString();break;
      }
    }
    result.append(r);
  }
  if (error)
    error->clear();
  return result;
}

bool MedicalRecord::supprimer(qint64 id, QString *error) {
  QSqlQuery q(OracleConnection::database());
  q.prepare("DELETE FROM medical_records WHERE id=?");
  q.addBindValue(QString::number(id));
  if (!q.exec())
    return fail(error, q.lastError().text());
  if (q.numRowsAffected() != 1)
    return fail(error, "Ce dossier n'existe plus.");
  if (error)
    error->clear();
  return true;
}

bool MedicalRecord::modifier(QString *error) {
  if (storageId <= 0) {
    if (error)
      *error = "Dossier non enregistré.";
    return false;
  }
  return enregistrer(*this, error);
}

QList<QPair<qint64, QString>> MedicalRecord::proprietaires(QString *error) {
  QList<QPair<qint64, QString>> result;
  QSqlQuery q(OracleConnection::database());
  q.prepare(OracleConnection::isOracle()
      ? "SELECT MIN(id_doss),TRIM(proprietaire) FROM medical WHERE TRIM(proprietaire) IS NOT NULL GROUP BY TRIM(proprietaire) ORDER BY TRIM(proprietaire)"
      : "SELECT MIN(id),TRIM(owner) FROM medical_records WHERE TRIM(owner)<>'' GROUP BY TRIM(owner) ORDER BY TRIM(owner)");
  if (!q.exec()) { if(error)*error=q.lastError().text(); return result; }
  while(q.next()) result.append({q.value(0).toLongLong(),q.value(1).toString()});
  if(error)error->clear();
  return result;
}

QString MedicalRecord::proprietaire(qint64 id, QString *error) {
  QSqlQuery query(OracleConnection::database());
  query.prepare(OracleConnection::isOracle()
                    ? "SELECT proprietaire FROM medical WHERE id_doss=:id"
                    : "SELECT owner FROM medical_records WHERE id=:id");
  query.bindValue(":id", QString::number(id));
  if (!query.exec()) {
    *error = query.lastError().text();
    return {};
  }
  if (!query.next() || query.value(0).toString().trimmed().isEmpty()) {
    *error = "Le dossier médical source n'existe plus ou son propriétaire est vide. Actualisez les dossiers.";
    return {};
  }
  error->clear();
  return query.value(0).toString().trimmed();
}

QString MedicalRecord::getFullName() const { return animal.name; }

QString MedicalRecord::getVaccinationStatus() const {
  return medical.vaccinationStatus;
}

bool MedicalRecord::operator==(const MedicalRecord &other) const {
  return medical.recordId == other.medical.recordId;
}

bool MedicalRecord::initialize(QSqlDatabase db, QString *error) {
  QSqlQuery q(db);
  if (!(q.prepare(R"(CREATE TABLE IF NOT EXISTS medical_records (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        animal_id TEXT NOT NULL, name TEXT NOT NULL, species TEXT NOT NULL, breed TEXT NOT NULL,
        age INTEGER NOT NULL CHECK(age BETWEEN 0 AND 30), sex TEXT NOT NULL, owner TEXT NOT NULL,
        consultation_date TEXT NOT NULL, reason TEXT NOT NULL, diagnosis TEXT NOT NULL,
        treatment TEXT NOT NULL, vaccinations TEXT NOT NULL, allergies TEXT NOT NULL,
        weight REAL NOT NULL CHECK(weight BETWEEN 0 AND 100), observations TEXT NOT NULL,
        vaccination_status TEXT NOT NULL CHECK(vaccination_status IN ('À jour','À renouveler'))
    ))") &&
        q.exec()))
    return fail(error, q.lastError().text());
  for (const auto &column : {QString("email"), QString("telephone")})
    if (!db.record("medical_records").contains(column) && !q.exec("ALTER TABLE medical_records ADD COLUMN " + column + " TEXT"))
      return fail(error, q.lastError().text());
  if (!db.record("medical_records").contains("id_local") &&
      !(q.prepare("ALTER TABLE medical_records ADD COLUMN id_local INTEGER") &&
        q.exec()))
    return fail(error, q.lastError().text());
  if (!db.record("medical_records").contains("id_service") &&
      !(q.prepare(
            "ALTER TABLE medical_records ADD COLUMN id_service INTEGER") &&
        q.exec()))
    return fail(error, q.lastError().text());
  if (error) error->clear();
  return true;
}

bool MedicalRecord::enregistrer(MedicalRecord &r, QString *error) {
  if (r.animal.animalId.trimmed().isEmpty() ||
      r.animal.name.trimmed().isEmpty() || r.animal.owner.trimmed().isEmpty() ||
      !r.medical.consultationDate.isValid())
    return fail(error, "Renseignez l'identifiant de l'animal, son nom, son "
                       "propriétaire et une date valide.");
  for (const auto &value :
       {r.animal.animalId, r.animal.name, r.animal.owner, r.animal.breed})
    if (value.size() > 120)
      return fail(error, "Les informations de l'animal sont limitées à 120 "
                         "caractères par champ.");
  for (const auto &value :
       {r.medical.reason, r.medical.diagnosis, r.medical.treatment,
        r.medical.vaccinations, r.medical.allergies, r.medical.observations})
    if (value.size() > 5000)
      return fail(error,
                  "Chaque note médicale est limitée à 5 000 caractères.");
  const bool oracle = OracleConnection::isOracle();
  if (!QStringList{"Chien", "Chat", "Lapin", "Oiseau"}.contains(
          r.animal.species) ||
      r.animal.age < 0 || r.animal.age > 30 ||
      !std::isfinite(r.getPoids()) || r.getPoids() < 0 || r.getPoids() > 100)
    return fail(error, "Vérifiez l'espèce, l'âge et le poids.");
  if (!oracle && (!QStringList{"Mâle", "Femelle"}.contains(r.animal.sex) ||
                  !QStringList{"À jour", "À renouveler"}.contains(r.medical.vaccinationStatus)))
    return fail(error, "Vérifiez le sexe et le statut vaccinal.");
  if (oracle && r.medical.employeeId <= 0)
    return fail(error, "Choisissez l’employé responsable du dossier.");
  QSqlQuery q(OracleConnection::database());
  const bool sharedEmail = oracle && oracleHasOwnerEmail();
  if (oracle) {
    const QString fields = "raf_animal,nom_animal,espece,race,age,poids,proprietaire,"
                           "date_consultation,motif,diagnostic,id_emp,telephone";
    auto columns = fields.split(',');
    if (sharedEmail) columns.append("email");
    if (r.storageId > 0)
      q.prepare("UPDATE medical SET " + columns.join("=?,") + "=? WHERE id_doss=?");
    else
      q.prepare("INSERT INTO medical(" + columns.join(',') + ") VALUES(" +
                QStringList(columns.size(), QString("?")).join(',') + ")");
  }
  else
    q.prepare(
        r.storageId > 0
            ? "UPDATE medical_records SET "
              "animal_id=?,name=?,species=?,breed=?,age=?,sex=?,owner=?,"
              "consultation_date=?,reason=?,diagnosis=?,treatment=?,"
              "vaccinations=?,allergies=?,weight=?,observations=?,vaccination_"
              "status=?,id_local=?,id_service=?,email=?,telephone=? WHERE id=?"
            : "INSERT INTO "
              "medical_records(animal_id,name,species,breed,age,sex,owner,"
              "consultation_date,reason,diagnosis,treatment,vaccinations,"
              "allergies,weight,observations,vaccination_status,id_local,id_"
              "service,email,telephone) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)");
  for (const auto &s :
       {r.animal.animalId, r.animal.name, r.animal.species, r.animal.breed})
    q.addBindValue(clean(s));
  q.addBindValue(r.animal.age);
  if (oracle)
    q.addBindValue(r.getPoids() > 0 ? QVariant(r.getPoids()) : QVariant(QMetaType(QMetaType::Double)));
  else
    q.addBindValue(clean(r.animal.sex));
  q.addBindValue(clean(r.animal.owner));
  q.addBindValue(r.medical.consultationDate.toString(Qt::ISODate));
  q.addBindValue(clean(r.medical.reason));
  q.addBindValue(clean(r.medical.diagnosis));
  if(!oracle) {
    for(const auto &s:{r.medical.treatment,r.medical.vaccinations,r.medical.allergies}) q.addBindValue(clean(s));
    q.addBindValue(r.medical.weight);
    q.addBindValue(clean(r.medical.observations));
    q.addBindValue(r.medical.vaccinationStatus);
  }
  if (oracle) {
    q.addBindValue(r.medical.employeeId);
    q.addBindValue(clean(r.getTelephone()));
    if (sharedEmail) q.addBindValue(clean(r.getEmail()));
  }
  else {
    q.addBindValue(nullableId(r.medical.localId));
    q.addBindValue(nullableId(r.medical.serviceId));
    q.addBindValue(clean(r.getEmail()));
    q.addBindValue(clean(r.getTelephone()));
  }
  if (r.storageId > 0)
    q.addBindValue(QString::number(r.storageId));
  if (!q.exec())
    return fail(error, q.lastError().text());
  if (q.numRowsAffected() != 1)
    return fail(error, "Ce dossier n'existe plus. Actualisez la liste.");
  if (r.storageId == 0)
    r.storageId = OracleConnection::insertedId(q, "medical_records");
  r.medical.recordId = number(r.storageId);
  if (error)
    error->clear();
  return true;
}

bool MedicalRecord::seedExamples(QString *error) {
  QString loadError;
  const auto records = afficher(&loadError);
  if (!loadError.isEmpty())
    return fail(error, loadError);
  if (!records.isEmpty())
    return true;
  auto db = OracleConnection::database();
  if (!db.transaction())
    return fail(error, db.lastError().text());
  for (auto r : examples())
    if (!enregistrer(r, error)) {
      db.rollback();
      return false;
    }
  if (!db.commit()) {
    db.rollback();
    return fail(error, db.lastError().text());
  }
  return true;
}

bool MedicalRecord::importInitial(QString *error) {
  auto db = OracleConnection::database();
  if (!db.transaction())
    return fail(error, db.lastError().text());
  QSqlQuery q(db);
  auto abort = [&] {
    const auto message = q.lastError().text();
    q.finish();
    db.rollback();
    return fail(error, message);
  };
  if (!(q.prepare("SELECT 1 FROM integration_migrations WHERE "
                  "name='medical-reference-ui-v1'") &&
        q.exec()))
    return abort();
  const bool imported = q.next();
  q.finish();
  if (imported) {
    db.rollback();
    return true;
  }
  if (!(q.prepare("SELECT COUNT(*) FROM medical_records") && q.exec()) ||
      !q.next())
    return abort();
  const bool empty = q.value(0).toInt() == 0;
  q.finish();
  if (empty)
    for (auto record : examples()) {
      if (!enregistrer(record, error)) {
        db.rollback();
        return false;
      }
    }
  if (!(q.prepare("INSERT INTO integration_migrations(name) "
                  "VALUES('medical-reference-ui-v1')") &&
        q.exec()))
    return abort();
  if (!db.commit()) {
    db.rollback();
    return fail(error, db.lastError().text());
  }
  if (error)
    error->clear();
  return true;
}

QString MedicalRecord::reportHtml(const QVector<MedicalRecord> &records,
                                  bool demo) {
  auto escape = [](const QString &s) {
    return Invoice::escape(s).replace("\n", "<br>");
  };
  QString html =
      "<html><head><meta charset='utf-8'><style>body{font-family:'Segoe "
      "UI';color:#294c56;font-size:10pt;}h1{color:#267483;}h2{color:#267483;"
      "font-size:15pt;}th{background:#e5f1f3;text-align:left;}td,th{padding:"
      "8px;}table{border-collapse:collapse;width:100%;}p{line-height:140%;}</"
      "style></head><body><h1>ANIWORLD · Dossiers médicaux</h1>";
  html += "<p>Édition du " + QDate::currentDate().toString("dd/MM/yyyy") +
          " · " + QString::number(records.size()) + " consultation(s)" +
          (demo ? " · DÉMONSTRATION — données fictives" : "") + "</p>";
  for (int i = 0; i < records.size(); ++i) {
    const auto &r = records[i];
    html += "<div" + QString(i ? " style='page-break-before:always'" : "") +
            "><h2>" + escape(r.animal.name) + " · " +
            escape(r.medical.recordId) + "</h2><table>";
    auto row = [&](const QString &name, const QString &value) {
      html += "<tr><th width='27%'>" + name + "</th><td>" + escape(value) +
              "</td></tr>";
    };
    row("Animal",
        r.animal.animalId + " · " + r.animal.species + " · " + r.animal.breed);
    if (r.animal.sex.isEmpty())
      row("Âge", QString::number(r.animal.age) + " ans");
    else
      row("Âge / sexe", QString::number(r.animal.age) + " ans · " + r.animal.sex);
    row("Propriétaire", r.animal.owner);
    row("Consultation", r.medical.consultationDate.toString("dd/MM/yyyy"));
    row("Poids", r.getPoids() > 0 ? QString::number(r.getPoids(), 'f', 2) + " kg" : "Non renseigné");
    if(!OracleConnection::isOracle())row("Statut vaccinal", r.medical.vaccinationStatus);
    html += "</table>";
    for (const auto &item : QList<QPair<QString, QString>>{
             {"Motif", r.medical.reason},
             {"Diagnostic", r.medical.diagnosis},
             {"Traitement", r.medical.treatment},
             {"Vaccinations", r.medical.vaccinations},
             {"Allergies", r.medical.allergies},
             {"Observations", r.medical.observations}})
      if(!OracleConnection::isOracle() || item.first=="Motif" || item.first=="Diagnostic")html += "<p><b>" + item.first + "</b><br>" +
              (item.second.trimmed().isEmpty() ? "Non renseigné"
                                               : escape(item.second)) +
              "</p>";
    html += "</div>";
  }
  return html + "</body></html>";
}

bool MedicalRecord::saveSupplement(QString *error, bool weightSavedInOracle) const {
 if(!OracleConnection::isOracle()) { auto copy=*this; return copy.modifier(error); }
 if(storageId<=0){if(error)*error="Enregistrez d'abord le dossier.";return false;}
 QJsonObject o{{"id",QString::number(storageId)},{"animal",animal.animalId},
 {"email",getEmail()},{"treatment",medical.treatment},{"vaccinations",medical.vaccinations},{"allergies",medical.allergies},
 {"observations",medical.observations},{"status",medical.vaccinationStatus}};
 return ModuleSupplements::update("medical",[&](QJsonArray &rows){
  for (int i=0; i<rows.size(); ++i) {
    const auto old = rows[i].toObject();
    if (old["id"] != o["id"]) continue;
    if (!weightSavedInOracle && old["animal"] == o["animal"] && old.contains("weight"))
      o["weight"] = old["weight"];
    rows[i] = o;
    return true;
  }
  rows.append(o);return true;
 },error);
}
