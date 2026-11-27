#include "gmailsmtpclient.h"
#include "mailconfig.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QInputDialog>
#include <QLineEdit>
#include <QSslSocket>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

namespace {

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

const QString kPasswordTarget = QStringLiteral("ANIWORLD-Mail/Gmail-AppPassword/ANIMWORLD@gmail.com");

QString normalizePassword(QString p)
{
    p.remove(QLatin1Char(' '));
    return p.trimmed();
}

QString readStoredPassword()
{
#ifdef Q_OS_WIN
    const std::wstring target = kPasswordTarget.toStdWString();
    PCREDENTIALW credential = nullptr;
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential)) return QString();
    const QByteArray bytes(reinterpret_cast<const char *>(credential->CredentialBlob),
                           static_cast<int>(credential->CredentialBlobSize));
    CredFree(credential);
    return QString::fromUtf8(bytes);
#else
    return QString();
#endif
}

void storePassword(const QString &password)
{
#ifdef Q_OS_WIN
    const std::wstring target = kPasswordTarget.toStdWString();
    const std::wstring user = QString::fromUtf8(kGmailSender).toStdWString();
    const QByteArray bytes = password.toUtf8();
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = const_cast<LPWSTR>(target.c_str());
    c.UserName = const_cast<LPWSTR>(user.c_str());
    c.CredentialBlobSize = static_cast<DWORD>(bytes.size());
    c.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<char *>(bytes.constData()));
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    CredWriteW(&c, 0);
#else
    Q_UNUSED(password);
#endif
}

void forgetPassword()
{
#ifdef Q_OS_WIN
    CredDeleteW(kPasswordTarget.toStdWString().c_str(), CRED_TYPE_GENERIC, 0);
#endif
}

// Envoie une commande et verifie le code attendu.
bool command(Reader &r, const QByteArray &cmd, int expected, QString *error)
{
    if (!writeAll(*r.socket, cmd + "\r\n")) {
        if (error) *error = QStringLiteral("Connexion a Gmail interrompue.");
        return false;
    }
    int code = 0;
    QString text;
    if (!readReply(r, &code, &text)) {
        if (error) *error = QStringLiteral("Gmail n'a pas repondu (delai depasse).");
        return false;
    }
    if (code != expected) {
        if (error) {
            if (code == 535)
                *error = QStringLiteral("Gmail a refuse le mot de passe d'application. "
                                        "Verifiez-le dans mailconfig.h (Compte Google > Securite > "
                                        "Mots de passe d'application).");
            else
                *error = QStringLiteral("Gmail a repondu : %1").arg(text.trimmed());
        }
        return false;
    }
    return true;
}

} // namespace

bool GmailSmtpClient::send(const QByteArray &mimeMessage, const QString &fromEmail,
                           const QStringList &recipients, QString *error)
{
    // 1) mailconfig.h, 2) Gestionnaire d'identifiants Windows, 3) demande unique a l'utilisateur
    QString password = normalizePassword(QString::fromUtf8(kGmailAppPassword));
    bool fromPrompt = false;
    bool fromStore = false;
    if (password.isEmpty()) {
        password = normalizePassword(readStoredPassword());
        fromStore = !password.isEmpty();
    }
    if (password.isEmpty()) {
        // Fichier gmail_app_password.txt (une ligne) a cote de l'exe / dossier courant / AppData.
        const QStringList dossiers = {QCoreApplication::applicationDirPath(), QDir::currentPath(),
                                      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)};
        for (const QString &dossier : dossiers) {
            QFile f(QDir(dossier).filePath(QStringLiteral("gmail_app_password.txt")));
            if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                password = normalizePassword(QString::fromUtf8(f.readLine()));
                if (!password.isEmpty()) break;
            }
        }
    }
    if (password.isEmpty()) {
        // Aucune fenetre : le mot de passe se configure une seule fois.
        if (error) *error = QStringLiteral("Le mot de passe d'application Gmail n'est pas configure.\n"
                                           "Ecrivez-le une seule fois dans mailconfig.h (kGmailAppPassword) "
                                           "puis reconstruisez, ou placez-le dans gmail_app_password.txt "
                                           "a cote de ANIWORLD2.exe.");
        return false;
    }

    QSslSocket socket;
    socket.connectToHostEncrypted(QStringLiteral("smtp.gmail.com"), 465);
    if (!socket.waitForEncrypted(20000)) {
        if (error) *error = QStringLiteral("Impossible de se connecter a Gmail : %1\n"
                                           "Verifiez la connexion Internet.").arg(socket.errorString());
        return false;
    }

    Reader r;
    r.socket = &socket;
    int code = 0;
    QString text;
    if (!readReply(r, &code, &text) || code != 220) {
        if (error) *error = QStringLiteral("Reponse inattendue de Gmail : %1").arg(text.trimmed());
        return false;
    }

    if (!command(r, "EHLO aniworld", 250, error)) return false;
    if (!command(r, "AUTH LOGIN", 334, error)) return false;
    if (!command(r, fromEmail.toUtf8().toBase64(), 334, error)) return false;
    if (!command(r, password.toUtf8().toBase64(), 235, error)) {
        if (fromPrompt || fromStore) forgetPassword(); // mot de passe errone : on le redemandera
        return false;
    }
    if (fromPrompt) storePassword(password);
    if (!command(r, "MAIL FROM:<" + fromEmail.toUtf8() + ">", 250, error)) return false;
    for (const QString &to : recipients) {
        if (!command(r, "RCPT TO:<" + to.toUtf8() + ">", 250, error)) return false;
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
    if (!data.startsWith('.')) {} else data.prepend('.');
    data.replace("\r\n.", "\r\n..");
    if (!data.endsWith("\r\n")) data += "\r\n";
    data += ".\r\n";

    if (!writeAll(socket, data)) {
        if (error) *error = QStringLiteral("Echec pendant l'envoi du message.");
        return false;
    }
    if (!readReply(r, &code, &text) || code != 250) {
        if (error) *error = QStringLiteral("Gmail n'a pas accepte le message : %1").arg(text.trimmed());
        return false;
    }

    writeAll(socket, "QUIT\r\n");
    socket.disconnectFromHost();
    return true;
}
