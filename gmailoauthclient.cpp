#include "gmailoauthclient.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QEventLoop>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QCryptographicHash>
#include <QHostAddress>
#include <QTimer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUrl>
#include <QUrlQuery>
#include <QWidget>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

namespace {

const QString kClinicEmail = QStringLiteral("ANIMWORLD@gmail.com");
const QString kRefreshTokenTarget = QStringLiteral("ANIWORLD-Mail/Gmail-OAuth2/ANIMWORLD@gmail.com");
const QString kTokenEndpoint = QStringLiteral("https://oauth2.googleapis.com/token");
const QString kSendEndpoint = QStringLiteral("https://gmail.googleapis.com/gmail/v1/users/me/messages/send");
const QString kScope = QStringLiteral("openid email https://www.googleapis.com/auth/gmail.send");

QString appDataConfigPath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return dir + QStringLiteral("/google_oauth_client.json");
}

// Cherche google_oauth_client.json (ou client_secret*.json telecharge de Google)
// a cote de l'exe, dans le dossier courant, 3 dossiers parents et AppData.
QString findOAuthConfig()
{
    QStringList dirs;
    dirs << QCoreApplication::applicationDirPath() << QDir::currentPath();
    QDir up(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 3 && up.cdUp(); ++i)
        dirs << up.absolutePath();
    dirs << QFileInfo(appDataConfigPath()).absolutePath();
    dirs.removeDuplicates();

    for (const QString &dir : dirs) {
        const QString exact = dir + QStringLiteral("/google_oauth_client.json");
        if (QFileInfo::exists(exact)) return exact;
    }
    for (const QString &dir : dirs) {
        const QStringList files = QDir(dir).entryList(
            QStringList{QStringLiteral("client_secret*.json")}, QDir::Files);
        if (!files.isEmpty()) return dir + QLatin1Char('/') + files.first();
    }
    return QString();
}

// Si le fichier est introuvable, laisse l'utilisateur le choisir puis le copie dans AppData.
QString askUserForOAuthConfig()
{
    QWidget *parent = QApplication::activeWindow();
    const auto answer = QMessageBox::question(
        parent, QStringLiteral("Configuration Google manquante"),
        QStringLiteral("Le fichier client Google (google_oauth_client.json) est introuvable.\n\n"
                       "Voulez-vous selectionner le fichier JSON telecharge depuis Google Cloud ?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (answer != QMessageBox::Yes) return QString();

    const QString picked = QFileDialog::getOpenFileName(
        parent, QStringLiteral("Choisir le fichier JSON du client OAuth"),
        QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
        QStringLiteral("Fichier JSON (*.json)"));
    if (picked.isEmpty()) return QString();

    const QString target = appDataConfigPath();
    QDir().mkpath(QFileInfo(target).absolutePath());
    QFile::remove(target);
    if (!QFile::copy(picked, target)) return picked; // utilise le fichier choisi tel quel
    return target;
}

QString readCredential(const QString &targetName)
{
#ifdef Q_OS_WIN
    const std::wstring target = targetName.toStdWString();
    PCREDENTIALW credential = nullptr;
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential))
        return QString();
    const QByteArray bytes(reinterpret_cast<const char *>(credential->CredentialBlob),
                           static_cast<int>(credential->CredentialBlobSize));
    CredFree(credential);
    return QString::fromUtf8(bytes);
#else
    Q_UNUSED(targetName);
    return QString();
#endif
}

bool writeCredential(const QString &targetName, const QString &secret)
{
#ifdef Q_OS_WIN
    const std::wstring target = targetName.toStdWString();
    const std::wstring username = kClinicEmail.toStdWString();
    const QByteArray secretBytes = secret.toUtf8();
    CREDENTIALW credential{};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = const_cast<LPWSTR>(target.c_str());
    credential.UserName = const_cast<LPWSTR>(username.c_str());
    credential.CredentialBlobSize = static_cast<DWORD>(secretBytes.size());
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char *>(secretBytes.constData()));
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    return CredWriteW(&credential, 0) == TRUE;
#else
    Q_UNUSED(targetName);
    Q_UNUSED(secret);
    return false;
#endif
}

void eraseCredential(const QString &targetName)
{
#ifdef Q_OS_WIN
    const std::wstring target = targetName.toStdWString();
    CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0);
#else
    Q_UNUSED(targetName);
#endif
}

QByteArray formEncode(const QList<QPair<QString, QString>> &items)
{
    QUrlQuery query;
    for (const auto &item : items)
        query.addQueryItem(item.first, item.second);
    return query.toString(QUrl::FullyEncoded).toUtf8();
}

QJsonObject postJsonForm(const QString &url, const QByteArray &body,
                         int *statusCode, QString *networkError)
{
    QNetworkAccessManager manager;
    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    request.setTransferTimeout(30000);

    QNetworkReply *reply = manager.post(request, body);
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, [&]() {
        if (networkError) *networkError = QStringLiteral("Délai dépassé lors de la connexion à Google.");
        reply->abort();
        loop.quit();
    });
    timeout.start(32000);
    loop.exec();
    timeout.stop();

    if (statusCode)
        *statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError && networkError && networkError->isEmpty())
        *networkError = reply->errorString();

    const QByteArray responseBytes = reply->readAll();
    reply->deleteLater();
    const QJsonDocument document = QJsonDocument::fromJson(responseBytes);
    return document.isObject() ? document.object() : QJsonObject();
}

QJsonObject getJsonBearer(const QString &url, const QString &accessToken,
                          int *statusCode, QString *networkError)
{
    QNetworkAccessManager manager;
    QNetworkRequest request{QUrl(url)};
    request.setRawHeader("Authorization", "Bearer " + accessToken.toUtf8());
    request.setTransferTimeout(30000);

    QNetworkReply *reply = manager.get(request);
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, [&]() {
        if (networkError) *networkError = QStringLiteral("Délai dépassé lors de la vérification du compte Google.");
        reply->abort();
        loop.quit();
    });
    timeout.start(32000);
    loop.exec();
    timeout.stop();

    if (statusCode)
        *statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError && networkError && networkError->isEmpty())
        *networkError = reply->errorString();

    const QByteArray responseBytes = reply->readAll();
    reply->deleteLater();
    const QJsonDocument document = QJsonDocument::fromJson(responseBytes);
    return document.isObject() ? document.object() : QJsonObject();
}

QString jsonError(const QJsonObject &object, const QString &fallback)
{
    const QJsonObject error = object.value(QStringLiteral("error")).toObject();
    const QString description = error.value(QStringLiteral("message")).toString();
    if (!description.isEmpty()) return description;
    const QString errorCode = object.value(QStringLiteral("error_description")).toString();
    if (!errorCode.isEmpty()) return errorCode;
    return fallback;
}

QString randomUrlSafeString(int bytesCount)
{
    QByteArray bytes(bytesCount, '\0');
    QRandomGenerator *generator = QRandomGenerator::system();
    for (int i = 0; i < bytes.size(); ++i)
        bytes[i] = static_cast<char>(generator->generate() & 0xff);
    return QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding |
                                               QByteArray::OmitTrailingEquals));
}

} // namespace

bool GmailOAuthClient::loadOAuthClient(QString *error)
{
    QString configPath = findOAuthConfig();
    if (configPath.isEmpty()) configPath = askUserForOAuthConfig();
    QFile file(configPath);
    if (configPath.isEmpty() || !file.open(QIODevice::ReadOnly)) {
        if (error) {
            *error = QStringLiteral(
                "Le fichier google_oauth_client.json est introuvable.\n"
                "Placez-le a cote de ANIWORLD2.exe (%1) ou selectionnez-le quand l'application le demande.\n"
                "Il se cree dans Google Cloud : Identifiants > ID client OAuth > Application de bureau > Telecharger JSON.")
                         .arg(QDir::toNativeSeparators(QCoreApplication::applicationDirPath()));
        }
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        if (error) *error = QStringLiteral("Le fichier google_oauth_client.json n'est pas un JSON valide.");
        return false;
    }

    const QJsonObject root = document.object();
    QJsonObject credentials = root.value(QStringLiteral("installed")).toObject();
    if (credentials.isEmpty()) credentials = root.value(QStringLiteral("web")).toObject();
    m_clientId = credentials.value(QStringLiteral("client_id")).toString().trimmed();
    m_clientSecret = credentials.value(QStringLiteral("client_secret")).toString().trimmed();

    if (m_clientId.isEmpty() || !m_clientId.endsWith(QStringLiteral(".apps.googleusercontent.com"))) {
        if (error) *error = QStringLiteral("Le client_id Google est absent ou invalide dans google_oauth_client.json.");
        return false;
    }
    return true;
}

QString GmailOAuthClient::loadRefreshToken() const
{
    return readCredential(kRefreshTokenTarget);
}

bool GmailOAuthClient::saveRefreshToken(const QString &token, QString *error)
{
    if (token.isEmpty()) {
        if (error) *error = QStringLiteral("Google n'a pas fourni de refresh token. Réessayez la connexion et acceptez l'accès demandé.");
        return false;
    }
    if (!writeCredential(kRefreshTokenTarget, token)) {
        if (error) *error = QStringLiteral("Windows n'a pas pu enregistrer le jeton dans le Gestionnaire d'identifiants.");
        return false;
    }
    return true;
}

void GmailOAuthClient::deleteRefreshToken() const
{
    eraseCredential(kRefreshTokenTarget);
}

bool GmailOAuthClient::verifyClinicAccount(const QString &accessToken, QString *error)
{
    int status = 0;
    QString networkError;
    const QJsonObject profile = getJsonBearer(
        QStringLiteral("https://openidconnect.googleapis.com/v1/userinfo"),
        accessToken, &status, &networkError);
    if (status != 200) {
        if (error) *error = networkError.isEmpty()
            ? jsonError(profile, QStringLiteral("Impossible de vérifier le compte Google connecté."))
            : networkError;
        return false;
    }

    const QString email = profile.value(QStringLiteral("email")).toString();
    const bool verified = profile.value(QStringLiteral("email_verified")).toBool(false);
    if (!verified || email.compare(kClinicEmail, Qt::CaseInsensitive) != 0) {
        if (error) {
            *error = QStringLiteral("Le compte Google connecté est « %1 ». Connectez-vous avec %2 pour envoyer au nom de la clinique.")
                         .arg(email.isEmpty() ? QStringLiteral("inconnu") : email, kClinicEmail);
        }
        return false;
    }
    return true;
}

bool GmailOAuthClient::refreshAccessToken(QString *error, bool *invalidGrant)
{
    if (invalidGrant) *invalidGrant = false;
    const QString refreshToken = loadRefreshToken();
    if (refreshToken.isEmpty()) return false;

    QList<QPair<QString, QString>> fields{
        {QStringLiteral("client_id"), m_clientId},
        {QStringLiteral("refresh_token"), refreshToken},
        {QStringLiteral("grant_type"), QStringLiteral("refresh_token")}
    };
    if (!m_clientSecret.isEmpty())
        fields.append({QStringLiteral("client_secret"), m_clientSecret});

    int status = 0;
    QString networkError;
    const QJsonObject response = postJsonForm(kTokenEndpoint, formEncode(fields), &status, &networkError);
    if (status != 200) {
        const QString code = response.value(QStringLiteral("error")).toString();
        if (invalidGrant && code == QStringLiteral("invalid_grant")) *invalidGrant = true;
        if (error) *error = networkError.isEmpty()
            ? jsonError(response, QStringLiteral("Google a refusé le renouvellement du jeton (HTTP %1). ").arg(status))
            : networkError;
        return false;
    }

    m_accessToken = response.value(QStringLiteral("access_token")).toString();
    if (m_accessToken.isEmpty()) {
        if (error) *error = QStringLiteral("Google n'a pas retourné de jeton d'accès.");
        return false;
    }

    const QString rotatedRefreshToken = response.value(QStringLiteral("refresh_token")).toString();
    if (!rotatedRefreshToken.isEmpty() && !saveRefreshToken(rotatedRefreshToken, error))
        return false;
    return verifyClinicAccount(m_accessToken, error);
}

bool GmailOAuthClient::exchangeAuthorizationCode(const QString &code,
                                                  const QString &verifier,
                                                  const QString &redirectUri,
                                                  QString *error)
{
    QList<QPair<QString, QString>> fields{
        {QStringLiteral("client_id"), m_clientId},
        {QStringLiteral("code"), code},
        {QStringLiteral("code_verifier"), verifier},
        {QStringLiteral("grant_type"), QStringLiteral("authorization_code")},
        {QStringLiteral("redirect_uri"), redirectUri}
    };
    if (!m_clientSecret.isEmpty())
        fields.append({QStringLiteral("client_secret"), m_clientSecret});

    int status = 0;
    QString networkError;
    const QJsonObject response = postJsonForm(kTokenEndpoint, formEncode(fields), &status, &networkError);
    if (status != 200) {
        if (error) *error = networkError.isEmpty()
            ? jsonError(response, QStringLiteral("Échec de l'autorisation Google (HTTP %1).").arg(status))
            : networkError;
        return false;
    }

    m_accessToken = response.value(QStringLiteral("access_token")).toString();
    const QString refreshToken = response.value(QStringLiteral("refresh_token")).toString();
    if (m_accessToken.isEmpty()) {
        if (error) *error = QStringLiteral("Google n'a pas retourné de jeton d'accès.");
        return false;
    }
    if (!verifyClinicAccount(m_accessToken, error)) return false;
    return saveRefreshToken(refreshToken, error);
}

bool GmailOAuthClient::authorizeInBrowser(QString *error, QWidget *parent)
{
    Q_UNUSED(parent);
    QTcpServer server;
    if (!server.listen(QHostAddress::LocalHost, 0)) {
        if (error) *error = QStringLiteral("Impossible de démarrer le retour OAuth local : %1").arg(server.errorString());
        return false;
    }

    const QString redirectUri = QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
    const QString verifier = randomUrlSafeString(48);
    const QString challenge = QString::fromLatin1(
        QCryptographicHash::hash(verifier.toUtf8(), QCryptographicHash::Sha256)
            .toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
    const QString state = randomUrlSafeString(32);

    QUrl authorizationUrl(QStringLiteral("https://accounts.google.com/o/oauth2/v2/auth"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("client_id"), m_clientId);
    query.addQueryItem(QStringLiteral("redirect_uri"), redirectUri);
    query.addQueryItem(QStringLiteral("response_type"), QStringLiteral("code"));
    query.addQueryItem(QStringLiteral("scope"), kScope);
    query.addQueryItem(QStringLiteral("access_type"), QStringLiteral("offline"));
    query.addQueryItem(QStringLiteral("prompt"), QStringLiteral("select_account consent"));
    query.addQueryItem(QStringLiteral("login_hint"), kClinicEmail);
    query.addQueryItem(QStringLiteral("state"), state);
    query.addQueryItem(QStringLiteral("code_challenge"), challenge);
    query.addQueryItem(QStringLiteral("code_challenge_method"), QStringLiteral("S256"));
    authorizationUrl.setQuery(query);

    QString authorizationCode;
    QString callbackError;
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);

    QObject::connect(&server, &QTcpServer::newConnection, &loop, [&]() {
        while (server.hasPendingConnections()) {
            QTcpSocket *socket = server.nextPendingConnection();
            auto *requestBuffer = new QByteArray;
            QObject::connect(socket, &QTcpSocket::readyRead, &loop,
                             [&, socket, requestBuffer]() {
                requestBuffer->append(socket->readAll());
                if (!requestBuffer->contains("\r\n\r\n")) return;
                const QByteArray firstLine = requestBuffer->left(requestBuffer->indexOf("\r\n"));
                const QList<QByteArray> parts = firstLine.split(' ');
                if (parts.size() < 2 || parts.at(0) != "GET") {
                    callbackError = QStringLiteral("Réponse OAuth locale invalide.");
                } else {
                    const QUrl callbackUrl(QStringLiteral("http://127.0.0.1") + QString::fromUtf8(parts.at(1)));
                    const QUrlQuery callbackQuery(callbackUrl);
                    if (!callbackQuery.hasQueryItem(QStringLiteral("code"))
                        && !callbackQuery.hasQueryItem(QStringLiteral("error"))) {
                        socket->write("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                        socket->flush();
                        socket->disconnectFromHost();
                        delete requestBuffer;
                        return;
                    }
                    const QString returnedState = callbackQuery.queryItemValue(QStringLiteral("state"));
                    authorizationCode = callbackQuery.queryItemValue(QStringLiteral("code"));
                    const QString googleError = callbackQuery.queryItemValue(QStringLiteral("error"));
                    if (!googleError.isEmpty()) callbackError = QStringLiteral("Google a annulé/refusé l'autorisation : %1").arg(googleError);
                    else if (returnedState != state) callbackError = QStringLiteral("Échec de validation de sécurité OAuth (state incorrect).");
                    else if (authorizationCode.isEmpty()) callbackError = QStringLiteral("Google n'a pas retourné de code d'autorisation.");
                }
                const QByteArray page = callbackError.isEmpty()
                    ? QByteArray("<html><meta charset='utf-8'><body><h2>Compte Google connecté.</h2><p>Vous pouvez fermer cette page et revenir à ANIWORLD.</p></body></html>")
                    : QByteArray("<html><meta charset='utf-8'><body><h2>Connexion non terminée.</h2><p>Revenez à ANIWORLD.</p></body></html>");
                socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\nContent-Length: "
                              + QByteArray::number(page.size()) + "\r\n\r\n" + page);
                socket->flush();
                socket->disconnectFromHost();
                loop.quit();
            });
            QObject::connect(socket, &QTcpSocket::disconnected, socket, &QTcpSocket::deleteLater);
        }
    });
    QObject::connect(&timeout, &QTimer::timeout, &loop, [&]() {
        callbackError = QStringLiteral("La confirmation Google a expiré. Relancez l'envoi et terminez la connexion.");
        loop.quit();
    });

    if (!QDesktopServices::openUrl(authorizationUrl)) {
        if (error) *error = QStringLiteral("Impossible d'ouvrir le navigateur système pour l'autorisation Google.");
        return false;
    }

    timeout.start(180000);
    loop.exec();
    timeout.stop();
    server.close();
    if (!callbackError.isEmpty()) {
        if (error) *error = callbackError;
        return false;
    }
    return exchangeAuthorizationCode(authorizationCode, verifier, redirectUri, error);
}

bool GmailOAuthClient::ensureAccessToken(QString *error, QWidget *parent)
{
    if (!loadOAuthClient(error)) return false;

    bool invalidGrant = false;
    QString refreshError;
    if (!loadRefreshToken().isEmpty() && refreshAccessToken(&refreshError, &invalidGrant))
        return true;

    if (!loadRefreshToken().isEmpty() && !invalidGrant) {
        if (error) *error = refreshError;
        return false;
    }
    if (invalidGrant) deleteRefreshToken();
    return authorizeInBrowser(error, parent);
}

bool GmailOAuthClient::sendMimeMessage(const QByteArray &mimeMessage, QString *error,
                                       QWidget *parent)
{
    if (!ensureAccessToken(error, parent)) return false;

    const QByteArray raw = mimeMessage.toBase64(QByteArray::Base64UrlEncoding |
                                                 QByteArray::OmitTrailingEquals);
    const QByteArray payload = QJsonDocument(QJsonObject{
        {QStringLiteral("raw"), QString::fromLatin1(raw)}
    }).toJson(QJsonDocument::Compact);

    QNetworkAccessManager manager;
    QNetworkRequest request{QUrl(kSendEndpoint)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setRawHeader("Authorization", "Bearer " + m_accessToken.toUtf8());
    request.setTransferTimeout(30000);

    QNetworkReply *reply = manager.post(request, payload);
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, [&]() {
        if (error) *error = QStringLiteral("Délai dépassé pendant l'envoi du message à Gmail.");
        reply->abort();
        loop.quit();
    });
    timeout.start(32000);
    loop.exec();
    timeout.stop();

    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray responseBytes = reply->readAll();
    const QString networkError = reply->errorString();
    reply->deleteLater();
    const QJsonDocument responseDoc = QJsonDocument::fromJson(responseBytes);

    if (status >= 200 && status < 300) return true;
    const QJsonObject response = responseDoc.isObject() ? responseDoc.object() : QJsonObject();
    if (error) {
        *error = response.isEmpty()
            ? QStringLiteral("Gmail n'a pas accepté le message (HTTP %1) : %2").arg(status).arg(networkError)
            : jsonError(response, QStringLiteral("Gmail n'a pas accepté le message (HTTP %1).").arg(status));
    }
    return false;
}
