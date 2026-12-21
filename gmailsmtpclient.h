#ifndef GMAILSMTPCLIENT_H
#define GMAILSMTPCLIENT_H

#include <QByteArray>
#include <QString>
#include <QStringList>

// Envoi SMTP via smtp.gmail.com:465 (TLS) avec le compte et le mot de passe
// d'application definis dans mailconfig.h (ou mail_config.ini).
class GmailSmtpClient
{
public:
    // Verification : ouvre une session SMTP et s'authentifie, sans envoyer de message.
    bool verify(QString *error);

    bool send(const QByteArray &mimeMessage, const QString &fromEmail,
              const QStringList &recipients, QString *error);

    static QString senderEmail();
    static QString senderName();
    static bool isPasswordSet();
};

#endif // GMAILSMTPCLIENT_H
