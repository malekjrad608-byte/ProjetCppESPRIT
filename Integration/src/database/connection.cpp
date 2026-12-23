#include "connection.h"

#include "oracleconnection.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStringList>
#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#endif

namespace {
// Parametres communs de l'equipe (utilises si oracle.ini et les variables
// d'environnement ANIWORLD_ORACLE_* n'existent pas sur cette machine).
const char *const DSN = "Source_Projet2A18";
const char *const UTILISATEUR = "rawand";
const char *const MOT_DE_PASSE = "rawand123123";

QString configuredPassword(const QSettings &settings) {
    if (qEnvironmentVariableIsSet("ANIWORLD_ORACLE_PASSWORD"))
        return qEnvironmentVariable("ANIWORLD_ORACLE_PASSWORD");
#ifdef Q_OS_WIN
    const QString name = settings.value("oracle/passwordFile").toString();
    if (name.isEmpty()) return {};
    QFile file(QFileInfo(settings.fileName()).dir().filePath(name));
    if (!file.open(QIODevice::ReadOnly)) return {};
    QByteArray bytes = file.readAll();
    DATA_BLOB encrypted{static_cast<DWORD>(bytes.size()), reinterpret_cast<BYTE *>(bytes.data())};
    DATA_BLOB plain{};
    if (CryptUnprotectData(&encrypted, nullptr, nullptr, nullptr, nullptr,
                           CRYPTPROTECT_UI_FORBIDDEN, &plain)) {
        const QString password = QString::fromUtf8(reinterpret_cast<const char *>(plain.pbData), plain.cbData);
        SecureZeroMemory(plain.pbData, plain.cbData);
        LocalFree(plain.pbData);
        return password;
    }
#else
    Q_UNUSED(settings);
#endif
    return {};
}
}

Connection::Connection() { db = QSqlDatabase::addDatabase("QODBC"); }

Connection::~Connection() {
    if (db.isOpen())
        db.close();
}

Connection &Connection::createInstance() {
    static Connection instance;
    return instance;
}

bool Connection::createConnection(const QString &configPath) {
    if (db.isOpen())
        return true;

    const QSettings settings(configPath.isEmpty() ? OracleConnection::defaultConfigPath() : configPath, QSettings::IniFormat);
    db.setDatabaseName(qEnvironmentVariable("ANIWORLD_ORACLE_DSN", settings.value("oracle/dsn", DSN).toString()));
    db.setUserName(qEnvironmentVariable("ANIWORLD_ORACLE_USER", settings.value("oracle/username", UTILISATEUR).toString()));
    const QString password = configuredPassword(settings);
    db.setPassword(password.isEmpty() ? QString(MOT_DE_PASSE) : password);

    if (!db.open()) {
        m_error = db.lastError().text();
        qDebug() << "Échec de la connexion :" << m_error;
        return false;
    }
    qDebug() << "Connexion établie";
    m_error.clear();
    verifierSchema();
    return true;
}

void Connection::verifierSchema() {
    m_idAuto = false;
    m_erreurSchemaEmployes = verifierSchemaEmployes();
    rafraichirColonneCarte();
    m_colonneIdDossier = (!colonneExiste("MEDICAL", "ID_DOSSIER") && colonneExiste("MEDICAL", "ID_DOSS"))
                             ? "ID_DOSS" : "ID_DOSSIER";
}

bool Connection::colonneExiste(const QString &table, const QString &colonne) {
    return !typeColonne(table, colonne).isEmpty();
}

bool Connection::isConnected()
{
    if (!db.isOpen())
        return false;

    QSqlQuery q(db);
    q.prepare("SELECT 1 FROM DUAL");
    if (q.exec() && q.next()) {
        q.finish();
        return true;
    }

    m_error = q.lastError().text();
    q.finish();
    db.close();
    return false;
}

bool Connection::tableExiste(const QString &nom)
{
    QSqlQuery q(db);
    q.prepare("SELECT COUNT(*) FROM USER_TABLES WHERE TABLE_NAME = :nom");
    q.bindValue(":nom", nom.toUpper());
    bool existe = false;
    if (q.exec() && q.next())
        existe = q.value(0).toInt() > 0;
    else
        m_error = q.lastError().text();
    q.finish();
    return existe;
}

// Type Oracle de la colonne (NUMBER, VARCHAR2, DATE...) ou chaine vide si la colonne n'existe pas.
QString Connection::typeColonne(const QString &table, const QString &colonne)
{
    QSqlQuery q(db);
    q.prepare("SELECT DATA_TYPE FROM USER_TAB_COLUMNS "
              "WHERE TABLE_NAME = :table AND COLUMN_NAME = :colonne");
    q.bindValue(":table", table.toUpper());
    q.bindValue(":colonne", colonne.toUpper());
    QString type;
    if (q.exec() && q.next())
        type = q.value(0).toString().toUpper();
    q.finish();
    return type;
}

bool Connection::colonneEstIdentity(const QString &table, const QString &colonne)
{
    QSqlQuery q(db);
    q.prepare("SELECT COUNT(*) FROM USER_TAB_IDENTITY_COLS "
              "WHERE TABLE_NAME = :table AND COLUMN_NAME = :colonne");
    q.bindValue(":table", table.toUpper());
    q.bindValue(":colonne", colonne.toUpper());
    bool identity = false;
    if (q.exec() && q.next())
        identity = q.value(0).toInt() > 0;
    q.finish();
    return identity;
}

// Vrai si un trigger actif BEFORE INSERT FOR EACH ROW de la table remplit
// :NEW.<colonne> avec une sequence (NEXTVAL), quel que soit le nom du trigger.
bool Connection::triggerAutoIncrementExiste(const QString &table, const QString &colonne)
{
    QSqlQuery q(db);
    q.prepare("SELECT T.TRIGGER_NAME, S.TEXT FROM USER_TRIGGERS T "
              "JOIN USER_SOURCE S ON S.NAME = T.TRIGGER_NAME AND S.TYPE = 'TRIGGER' "
              "WHERE T.TABLE_NAME = :table AND T.STATUS = 'ENABLED' "
              "AND INSTR(UPPER(T.TRIGGERING_EVENT), 'INSERT') > 0 "
              "AND T.TRIGGER_TYPE LIKE '%EACH ROW%' ORDER BY T.TRIGGER_NAME, S.LINE");
    q.bindValue(":table", table.toUpper());

    const QString cible = ":NEW." + colonne.toUpper();
    bool existe = false;
    QString nomCourant;
    QString corpsCourant;

    auto corpsValide = [&](const QString &corps) {
        const QString haut = corps.toUpper();
        int pos = haut.indexOf(cible);
        while (pos >= 0) {
            // ":NEW.ID_EMP" ne doit pas etre confondu avec ":NEW.ID_EMP_X"
            const int suite = pos + cible.size();
            const QChar c = suite < haut.size() ? haut.at(suite) : QChar(' ');
            if (!(c.isLetterOrNumber() || c == QLatin1Char('_'))) {
                return haut.contains("NEXTVAL");
            }
            pos = haut.indexOf(cible, suite);
        }
        return false;
    };

    if (q.exec()) {
        while (q.next()) {
            const QString nom = q.value(0).toString();
            if (!nomCourant.isEmpty() && nom != nomCourant) {
                if (corpsValide(corpsCourant)) {
                    existe = true;
                    break;
                }
                corpsCourant.clear();
            }
            nomCourant = nom;
            corpsCourant += q.value(1).toString() + QLatin1Char(' ');
        }
        if (!existe)
            existe = corpsValide(corpsCourant);
    }
    q.finish();
    return existe;
}

// Controle de conformite (lecture seule) de la table EMPLOYER.
// Retourne "" si les 17 colonnes existent, sinon la description de l'ecart.
QString Connection::verifierSchemaEmployes()
{
    if (!tableExiste("EMPLOYER"))
        return "La table EMPLOYER est absente du schéma Oracle de l'utilisateur connecté.";

    const QStringList attendues = {
        "ID_EMP", "NOM", "PRENOM", "CIN", "DATE_NAISS", "ADRESSE", "TEL", "POSTE",
        "COURRIEL", "COMPETENCES", "DATE_EMBAUCHE", "TYPE_CONTRAT", "SALAIRE", "CHARGE",
        "DISPONIBLE", "DISPO_REPOS", "ID_SERV"
    };
    QStringList absentes;
    for (const QString &colonne : attendues) {
        if (typeColonne("EMPLOYER", colonne).isEmpty())
            absentes << colonne;
    }
    if (!absentes.isEmpty())
        return "Colonnes absentes de la table EMPLOYER : " + absentes.join(", ") + ".";

    // ID_EMP : genere par Oracle (IDENTITY ou trigger + sequence) ou calcule par l'application.
    m_idAuto = colonneEstIdentity("EMPLOYER", "ID_EMP")
               || triggerAutoIncrementExiste("EMPLOYER", "ID_EMP");
    qDebug() << (m_idAuto ? "ID_EMP genere par Oracle" : "ID_EMP calcule par l'application (MAX+1)");
    return QString();
}

// Colonne facultative UID_BADGE : sa presence active le champ "Carte RFID"
// du formulaire employe et la lecture des badges depuis Oracle.
void Connection::rafraichirColonneCarte()
{
    m_colonneCarte.clear();
    if (db.isOpen()) {
        // UID_BADGE est la colonne deja presente dans le schema du projet.
        for (const QString &nom : {QStringLiteral("UID_BADGE"), QStringLiteral("CARTE_RFID")}) {
            if (!typeColonne("EMPLOYER", nom).isEmpty()) {
                m_colonneCarte = nom;
                break;
            }
        }
    }
    qDebug() << (m_colonneCarte.isEmpty()
                     ? QStringLiteral("Aucune colonne UID_BADGE dans EMPLOYER (badges via badges.csv)")
                     : QStringLiteral("Carte RFID stockee dans EMPLOYER.") + m_colonneCarte);
}
