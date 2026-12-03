#include "gmailsmtpclient.h"
#include "mailconfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSslSocket>

namespace {

struct SmtpConfig {
    QString user;
    QString password;
    QString name;
};

// Valeurs de mailconfig.h, remplacees si mail_config.ini existe a cote de l'exe.
SmtpConfig loadConfig()
{
    SmtpConfig c;
    c.user = QString::fromUtf8(kSmtpUser).trimmed();
    c.password = QString::fromUtf8(kSmtpAppPassword);
    c.name = QString::fromUtf8(kSenderName);

    const QStringList paths = { QCoreApplication::applicationDirPath() + QStringLiteral("/mail_config.ini"),
                                QDir::currentPath() + QStringLiteral("/mail_config.ini") };
    for (const QString &path : paths) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) continue;
        QString text = QString::fromUtf8(f.readAll());
        if (text.startsWith(QChar(0xFEFF))) text.remove(0, 1);
        const QStringList lines = text.split(QLatin1Char('\n'));
        for (const QString &raw : lines) {
            const QString line = raw.trimmed();
            if (line.isEmpty() || line.startsWith(QLatin1Char('#')) || line.startsWith(QLatin1Char(';')))
                continue;
            const int eq = line.indexOf(QLatin1Char('='));
            if (eq <= 0) continue;
            const QString k = line.left(eq).trimmed().toLower();
            const QString v = line.mid(eq + 1).trimmed();
            if (v.isEmpty()) continue;
            if (k == QLatin1String("user")) c.user = v;
            else if (k == QLatin1String("password")) c.password = v;
            else if (k == QLatin1String("name")) c.name = v;
        }
        break;
    }
    c.password.remove(QLatin1Char(' '));   // Google affiche le code par blocs de 4
    return c;
}

struct Reader {
    QSslSocket *socket = nullptr;
    QByteArray buffer;
};

bool readLine(Reader &r, QByteArray *line, int timeoutMs)
{
    while (true) {
        const int i = r.buffer.indexOf('\n');
        if (i >= 0) {
            *line = r.buffer.left(i).trimmed();
            r.buffer.remove(0, i + 1);
            return true;
        }
        if (r.socket->bytesAvailable() > 0) {
            r.buffer += r.socket->readAll();
            continue;
        }
        if (!r.socket->waitForReadyRead(timeoutMs)) return false;
    }
}

bool readReply(Reader &r, int *code, QString *text)
{
    text->clear();
    while (true) {
        QByteArray line;
        if (!readLine(r, &line, 30000)) return false;
        if (line.size() < 3) continue;
        *code = line.left(3).toInt();
        *text += QString::fromUtf8(line) + QLatin1Char('\n');
        if (line.size() == 3 || line.at(3) != '-') return true;
    }
}

bool writeAll(QSslSocket &s, const QByteArray &data)
{
    s.write(data);
    return s.waitForBytesWritten(180000);
}

bool command(Reader &r, const QByteArray &cmd, int expected, QString *error,
             int alternativeExpected = -1)
{
    if (!writeAll(*r.socket, cmd + "\r\n")) {
        if (error) *error = QStringLiteral("Connexion à Gmail interrompue.");
        return false;
    }
    int code = 0;
    QString text;
    if (!readReply(r, &code, &text)) {
        if (error) *error = QStringLiteral("Gmail n'a pas répondu (délai dépassé).");
        return false;
    }
    if (code != expected && code != alternativeExpected) {
        if (error) {
            *error = QStringLiteral("Gmail a répondu : %1").arg(text.trimmed());
        }
        return false;
    }
    return true;
}


// Connexion TLS + EHLO + AUTH LOGIN. Renvoie false avec un message clair si Gmail refuse.
bool openSession(QSslSocket &socket, Reader &r, const SmtpConfig &cfg, QString *error)
{
    int code = 0;
    QString text;
    socket.connectToHostEncrypted(QStringLiteral("smtp.gmail.com"), 465);
    if (!socket.waitForEncrypted(20000)) {
        if (error) *error = QStringLiteral("Impossible de se connecter à smtp.gmail.com : %1\n"
                                           "Vérifiez la connexion Internet (le port 465 doit être autorisé).")
                                .arg(socket.errorString());
        return false;
    }
    if (!readReply(r, &code, &text) || code != 220) {
        if (error) *error = QStringLiteral("Réponse inattendue de Gmail : %1").arg(text.trimmed());
        return false;
    }
    if (!command(r, "EHLO aniworld", 250, error)) return false;
    if (!command(r, "AUTH LOGIN", 334, error)) return false;
    if (!command(r, cfg.user.toUtf8().toBase64(), 334, error)) return false;

    if (!writeAll(socket, cfg.password.toUtf8().toBase64() + "\r\n")) {
        if (error) *error = QStringLiteral("Connexion à Gmail interrompue.");
        return false;
    }
    if (!readReply(r, &code, &text)) {
        if (error) *error = QStringLiteral("Gmail n'a pas répondu (délai dépassé).");
        return false;
    }
    if (code != 235) {
        if (error) {
            if (code == 534 || code == 535)
                *error = QStringLiteral("Gmail a refusé le mot de passe SMTP de %1. Vérifiez que c'est bien un "
                                        "MOT DE PASSE D'APPLICATION (16 lettres) et que la validation en 2 étapes "
                                        "est activée sur ce compte.").arg(cfg.user);
            else
                *error = QStringLiteral("Gmail a répondu : %1").arg(text.trimmed());
        }
        return false;
    }
    return true;
}

} // namespace

QString GmailSmtpClient::senderEmail() { return loadConfig().user; }
QString GmailSmtpClient::senderName() { return loadConfig().name; }
bool GmailSmtpClient::isPasswordSet() { return !loadConfig().password.isEmpty(); }

bool GmailSmtpClient::verify(QString *error)
{
    const SmtpConfig cfg = loadConfig();
    if (cfg.password.isEmpty()) {
        if (error) *error = QStringLiteral("Mot de passe SMTP non défini : ouvrez mailconfig.h et renseignez kSmtpAppPassword.");
        return false;
    }
    QSslSocket socket;
    Reader r;
    r.socket = &socket;
    if (!openSession(socket, r, cfg, error)) return false;
    writeAll(socket, "QUIT\r\n");
    socket.disconnectFromHost();
    return true;
}

bool GmailSmtpClient::send(const QByteArray &mimeMessage, const QString &fromEmail,
                           const QStringList &recipients, QString *error)
{
    const SmtpConfig cfg = loadConfig();
    if (cfg.password.isEmpty()) {
        if (error) *error = QStringLiteral("Mot de passe SMTP non défini : ouvrez mailconfig.h et renseignez kSmtpAppPassword.");
        return false;
    }
    QSslSocket socket;
    Reader r;
    r.socket = &socket;
    int code = 0;
    QString text;
    if (!openSession(socket, r, cfg, error)) return false;

    if (!command(r, "MAIL FROM:<" + fromEmail.toUtf8() + ">", 250, error)) return false;
    for (const QString &to : recipients) {
        if (!command(r, "RCPT TO:<" + to.toUtf8() + ">", 250, error, 251)) return false;
    }
    if (!command(r, "DATA", 354, error)) return false;

    // Retire l'en-tete Bcc (les destinataires caches sont deja passes par RCPT TO).
    QByteArray data;
    const int headerEnd = mimeMessage.indexOf("\r\n\r\n");
    const QByteArray headers = headerEnd >= 0 ? mimeMessage.left(headerEnd) : mimeMessage;
    const QByteArray body = headerEnd >= 0 ? mimeMessage.mid(headerEnd) : QByteArray();
    for (const QByteArray &line : headers.split('\n')) {
        if (line.trimmed().toLower().startsWith("bcc:")) continue;
        data += line.trimmed();
        data += "\r\n";
    }
    data.chop(2);
    data += body;
    if (data.startsWith('.')) data.prepend('.');
    data.replace("\r\n.", "\r\n..");
    if (!data.endsWith("\r\n")) data += "\r\n";
    data += ".\r\n";

    if (!writeAll(socket, data)) {
        if (error) *error = QStringLiteral("Échec pendant l'envoi du message.");
        return false;
    }
    if (!readReply(r, &code, &text) || code != 250) {
        if (error) *error = QStringLiteral("Gmail n'a pas accepté le message : %1").arg(text.trimmed());
        return false;
    }
    writeAll(socket, "QUIT\r\n");
    socket.disconnectFromHost();
    return true;
}
