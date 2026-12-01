#include "connection.h"

#include "oracleconnection.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>
#endif

namespace {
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

// Ctor
// Initialise l'attribut `db` avec le driver ODBC.
// On le fait dans le constructeur pour que `db` soit stocké dans le Singleton.
// Cela signifie que la même instance de `QSqlDatabase` sera utilisée partout dans l'application
// via le Singleton, au lieu de créer une nouvelle connexion à chaque fois.
Connection::Connection() {
    db = QSqlDatabase::addDatabase("QODBC");
}

//Dtor
// Ferme la connexion si elle est encore ouverte lorsque l'objet est détruit
Connection::~Connection() {
    if (db.isOpen())
        db.close(); // Libère proprement les ressources
}

// --- Accès à l'instance unique du Singleton ---
// Utilise la technique "Meyers Singleton" : instance statique locale
// Elle est créée la première fois qu'on appelle createInstance()
// et reste vivante pendant toute la durée du programme (thread-safe en C++11+)
Connection& Connection::createInstance() {
    static Connection instance;  // Instance unique du Singleton
    return instance; // Retourne une référence à cette instance
}


bool Connection::createConnection(const QString &configPath) {
    const QSettings settings(configPath.isEmpty() ? OracleConnection::defaultConfigPath() : configPath, QSettings::IniFormat);
    db.setDatabaseName(qEnvironmentVariable("ANIWORLD_ORACLE_DSN", settings.value("oracle/dsn", m_dsn).toString()));
    db.setUserName(qEnvironmentVariable("ANIWORLD_ORACLE_USER", settings.value("oracle/username", m_userName).toString()));
    db.setPassword(configuredPassword(settings));

    if (db.open()) {
        qDebug() << "Connexion établie";
        return true;
    }

    qDebug() << "Échec de la connexion :" << db.lastError().text();
    return false;
}

