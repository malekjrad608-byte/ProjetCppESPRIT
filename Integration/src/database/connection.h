#ifndef CONNECTION_H
#define CONNECTION_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QString>

/* Connexion Oracle UNIQUE de l'application integree (Singleton de Meyers).
 *
 * Avant l'integration, chaque module avait sa propre classe Connection.
 * Cette classe les remplace toutes : Services, Employes, Locaux et Dossiers
 * medicaux partagent la meme base et la meme session.
 * Toute QSqlQuery sans connexion explicite l'utilise (connexion Qt par defaut).
 */
class Connection {
public:
    static Connection &createInstance();

    // Ouvre la connexion (sans effet si elle est deja ouverte).
    bool createConnection(const QString &configPath = {});
    bool isOpen() const { return db.isOpen(); }
    bool isConnected();                      // interroge reellement Oracle
    QSqlDatabase database() const { return db; }
    QString lastError() const { return m_error; }
    QString databaseName() const { return db.databaseName(); }
    QString userName() const { return db.userName(); }

    // Outils communs : la base n'est jamais modifiee ici (lecture seule).
    bool tableExiste(const QString &nom);
    bool colonneExiste(const QString &table, const QString &colonne);
    void verifierSchema();                   // relance les controles ci-dessous

    // Module Employes : table EMPLOYER conforme, ID_EMP automatique, carte RFID.
    bool schemaEmployesOk() const { return m_erreurSchemaEmployes.isEmpty(); }
    QString erreurSchemaEmployes() const { return m_erreurSchemaEmployes; }
    bool idEmpAutomatique() const { return m_idAuto; }
    bool colonneCarteRfid() const { return !m_colonneCarte.isEmpty(); }
    QString nomColonneCarte() const { return m_colonneCarte; }
    void rafraichirColonneCarte();

    // Module Dossiers + proprietaires de Services : la cle primaire de MEDICAL
    // s'appelle ID_DOSS ou ID_DOSSIER selon la base ; le nom reel est detecte.
    QString colonneIdDossier() const { return m_colonneIdDossier; }

private:
    QSqlDatabase db;
    QString m_error;
    QString m_erreurSchemaEmployes;          // vide = schema conforme
    bool m_idAuto = false;
    QString m_colonneCarte;                  // vide = pas de colonne carte
    QString m_colonneIdDossier = "ID_DOSSIER";

    Connection();
    ~Connection();
    Connection(const Connection &) = delete;
    Connection &operator=(const Connection &) = delete;

    QString typeColonne(const QString &table, const QString &colonne);
    bool colonneEstIdentity(const QString &table, const QString &colonne);
    bool triggerAutoIncrementExiste(const QString &table, const QString &colonne);
    QString verifierSchemaEmployes();
};

#endif // CONNECTION_H
