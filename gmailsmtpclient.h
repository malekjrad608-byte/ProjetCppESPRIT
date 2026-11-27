#ifndef GMAILSMTPCLIENT_H
#define GMAILSMTPCLIENT_H

#include <QByteArray>
#include <QString>
#include <QStringList>

// Envoi direct via smtp.gmail.com:465 (TLS) avec mot de passe d'application.
// Aucune fenetre, aucun navigateur : l'utilisateur ecrit et clique Envoyer.
class GmailSmtpClient
{
public:
    bool send(const QByteArray &mimeMessage, const QString &fromEmail,
              const QStringList &recipients, QString *error);
};

#endif // GMAILSMTPCLIENT_H
