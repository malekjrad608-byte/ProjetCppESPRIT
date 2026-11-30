#ifndef GMAILSMTPCLIENT_H
#define GMAILSMTPCLIENT_H

#include <QByteArray>
#include <QString>
#include <QStringList>

// Envoi direct via smtp.gmail.com:465 (TLS) avec mot de passe d'application.
// Aucune fenetre, aucun navigateur : l'utilisateur ecrit et clique Envoyer.
class QWidget;
class GmailSmtpClient
{
public:
    static QString passwordFor(const QString &sender, QWidget *parent);
    static bool send(const QByteArray &mimeMessage, const QString &fromEmail,
              const QStringList &recipients, const QString &password, QString *error);
};

#endif // GMAILSMTPCLIENT_H
