#ifndef GMAILOAUTHCLIENT_H
#define GMAILOAUTHCLIENT_H

#include <QByteArray>
#include <QString>

class QWidget;

// Gmail API sender using Google OAuth 2.0 (Installed/Desktop application).
// The refresh token is stored in Windows Credential Manager, not in the project files.
class GmailOAuthClient
{
public:
    bool sendMimeMessage(const QByteArray &mimeMessage, QString *error,
                         QWidget *parent = nullptr);

private:
    QString m_clientId;
    QString m_clientSecret;
    QString m_accessToken;

    bool loadOAuthClient(QString *error);
    bool ensureAccessToken(QString *error, QWidget *parent);
    bool refreshAccessToken(QString *error, bool *invalidGrant = nullptr);
    bool authorizeInBrowser(QString *error, QWidget *parent);
    bool exchangeAuthorizationCode(const QString &code, const QString &verifier,
                                   const QString &redirectUri, QString *error);
    bool verifyClinicAccount(const QString &accessToken, QString *error);
    bool saveRefreshToken(const QString &token, QString *error);
    QString loadRefreshToken() const;
    void deleteRefreshToken() const;
};

#endif // GMAILOAUTHCLIENT_H
