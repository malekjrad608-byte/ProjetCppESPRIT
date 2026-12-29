#ifndef GMAILPROBE_H
#define GMAILPROBE_H

#include <QByteArray>
#include <QString>
#include <QTcpSocket>

// Verifie qu'une adresse Gmail existe vraiment, SANS mot de passe ni cle API :
// on demande directement au serveur de Google (port 25) s'il accepte la boite
// (commande RCPT TO), sans envoyer aucun message.
//   1  = la boite existe          0 = la boite n'existe pas
//  -1  = impossible de savoir (port 25 bloque, reseau, reponse temporaire...)
inline int verifierGmailExiste(const QString &email, QString *detail = nullptr)
{
    QTcpSocket socket;

    auto lireReponse = [&](int &code) -> bool {
        QByteArray tampon;
        while (true) {
            while (!tampon.contains('\n')) {
                if (!socket.waitForReadyRead(8000)) return false;
                tampon += socket.readAll();
            }
            // On traite ligne par ligne ; une reponse finit par "NNN " (espace).
            QList<QByteArray> lignes = tampon.split('\n');
            for (const QByteArray &l : lignes) {
                const QByteArray t = l.trimmed();
                if (t.size() >= 3 && (t.size() == 3 || t.at(3) == ' ')) {
                    code = t.left(3).toInt();
                    return true;
                }
            }
            if (!socket.waitForReadyRead(8000)) return false;
            tampon += socket.readAll();
        }
    };
    auto envoyer = [&](const QByteArray &cmd) {
        socket.write(cmd + "\r\n");
        return socket.waitForBytesWritten(8000);
    };

    socket.connectToHost(QStringLiteral("gmail-smtp-in.l.google.com"), 25);
    if (!socket.waitForConnected(8000)) {
        if (detail) *detail = QStringLiteral("Connexion impossible au serveur Google (le port 25 est peut-etre bloque par votre reseau).");
        return -1;
    }
    int code = 0;
    if (!lireReponse(code) || code != 220) {
        if (detail) *detail = QStringLiteral("Le serveur Google n'a pas repondu.");
        return -1;
    }
    if (!envoyer("EHLO aniworld.local") || !lireReponse(code) || code != 250) {
        if (detail) *detail = QStringLiteral("Dialogue refuse par le serveur Google.");
        return -1;
    }
    if (!envoyer("MAIL FROM:<>") || !lireReponse(code) || code != 250) {
        if (detail) *detail = QStringLiteral("Dialogue refuse par le serveur Google.");
        return -1;
    }
    if (!envoyer("RCPT TO:<" + email.toUtf8() + ">") || !lireReponse(code)) {
        if (detail) *detail = QStringLiteral("Pas de reponse du serveur Google.");
        return -1;
    }
    envoyer("QUIT");
    socket.disconnectFromHost();

    if (code == 250 || code == 251) return 1;
    if (code == 550 || code == 551 || code == 553 || code == 552) {
        if (detail) *detail = QStringLiteral("Cette adresse Gmail n'existe pas.");
        return 0;
    }
    if (detail) *detail = QStringLiteral("Google n'a pas donne de reponse definitive (code %1).").arg(code);
    return -1;
}

#endif // GMAILPROBE_H
