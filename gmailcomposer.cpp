#include "gmailcomposer.h"
#include "gmailsmtpclient.h"

#include <QApplication>
#include <QCoreApplication>
#include <QCompleter>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QListWidget>
#include <QInputDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QTextEdit>
#include <QTextCharFormat>
#include <QVBoxLayout>
#include <QUrl>
#include <QDateTime>
#include <QSet>
#include <QTimer>
#include <QFont>

namespace {

QByteArray base64Wrapped(const QByteArray &value)
{
    const QByteArray encoded = value.toBase64();
    QByteArray result;
    for (int i = 0; i < encoded.size(); i += 76) {
        result += encoded.mid(i, 76);
        result += "\r\n";
    }
    return result;
}

QString encodedHeader(const QString &value)
{
    return QStringLiteral("=?UTF-8?B?%1?=")
        .arg(QString::fromLatin1(value.toUtf8().toBase64()));
}

QStringList cleanEmailList(const QStringList &values)
{
    QStringList result;
    QSet<QString> seen;
    for (QString email : values) {
        email = email.trimmed();
        const QString key = email.toLower();
        if (!email.isEmpty() && !seen.contains(key)) {
            seen.insert(key);
            result.append(email);
        }
    }
    return result;
}

} // namespace

GmailComposerDialog::GmailComposerDialog(const QStringList &contacts,
                                         const QString &initialTo,
                                         const QString &initialSubject,
                                         const QString &initialBody,
                                         QWidget *parent)
    : QDialog(parent), m_contacts(contacts)
{
    buildUi(initialTo, initialSubject, initialBody);
}

void GmailComposerDialog::buildUi(const QString &initialTo,
                                  const QString &initialSubject,
                                  const QString &initialBody)
{
    setWindowTitle(QStringLiteral("Nouveau message — ANIWORLD Mail"));
    setWindowFlags(windowFlags() | Qt::WindowMinMaxButtonsHint);
    resize(900, 720);
    setMinimumSize(650, 540);
    setStyleSheet(
        "QDialog { background:#FFFFFF; }"
        "QLabel#mailHeader { background:#F5F7F8; color:#263238; font-size:14px; font-weight:700; padding:14px 18px; border-bottom:1px solid #E2E6E8; }"
        "QLineEdit#mailField { border:0; border-bottom:1px solid #D5DADD; border-radius:0; padding:12px 4px; background:#FFFFFF; color:#202124; font-size:14px; }"
        "QLineEdit#mailField:focus { border-bottom:2px solid #4A92A0; }"
        "QTextEdit#mailBody { border:0; background:#FFFFFF; color:#202124; font-size:14px; padding:12px 4px; selection-background-color:#C8E5EC; }"
        "QPushButton#mailSend { background:#0B6E83; color:white; border:0; border-radius:22px; padding:11px 28px; font-weight:700; }"
        "QPushButton#mailSend:hover { background:#07586A; }"
        "QPushButton#mailTool { background:#FFFFFF; border:1px solid #DDE3E6; border-radius:7px; padding:7px 12px; color:#42545A; }"
        "QPushButton#mailTool:hover { background:#F0F7F9; border-color:#9CCBD4; }"
        "QLabel#mailMuted { color:#75858B; font-size:12px; background:transparent; }"
        "QListWidget#mailFiles { border:1px solid #E4E9EB; border-radius:8px; background:#FAFCFD; padding:5px; }");

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 14);
    root->setSpacing(0);

    QLabel *header = new QLabel(QStringLiteral("Nouveau message"));
    header->setObjectName("mailHeader");
    root->addWidget(header);

    QWidget *accountRow = new QWidget;
    QHBoxLayout *accountLayout = new QHBoxLayout(accountRow);
    accountLayout->setContentsMargins(20, 8, 20, 4);
    QLabel *fromLabel = new QLabel(QStringLiteral("De :"));
    fromLabel->setStyleSheet("color:#68777D; font-size:13px; background:transparent;");
    m_from = new QLineEdit(GmailSmtpClient::senderEmail());
    m_from->setObjectName("mailField");
    m_from->setReadOnly(true);
    m_from->setToolTip(QStringLiteral(
        "Compte expéditeur de l'application (défini dans mailconfig.h)."));
    accountLayout->addWidget(fromLabel);
    accountLayout->addWidget(m_from, 1);
    root->addWidget(accountRow);

    auto makeRecipientRow = [&](const QString &label, QLineEdit *&edit,
                                const QString &placeholder) {
        QWidget *row = new QWidget;
        QHBoxLayout *layout = new QHBoxLayout(row);
        layout->setContentsMargins(20, 0, 20, 0);
        layout->setSpacing(14);
        QLabel *lab = new QLabel(label);
        lab->setFixedWidth(28);
        lab->setStyleSheet("color:#68777D; font-size:13px; background:transparent;");
        edit = new QLineEdit;
        edit->setObjectName("mailField");
        edit->setPlaceholderText(placeholder);
        QCompleter *completer = new QCompleter(m_contacts, edit);
        completer->setCaseSensitivity(Qt::CaseInsensitive);
        completer->setFilterMode(Qt::MatchContains);
        completer->setCompletionMode(QCompleter::PopupCompletion);
        completer->setMaxVisibleItems(8);
        edit->setCompleter(completer);
        layout->addWidget(lab);
        layout->addWidget(edit, 1);
        root->addWidget(row);
    };

    makeRecipientRow(QStringLiteral("À"), m_to,
                     QStringLiteral("Nom ou adresse e-mail (plusieurs adresses séparées par une virgule)"));
    makeRecipientRow(QStringLiteral("Cc"), m_cc, QStringLiteral("Ajouter des destinataires en copie"));
    makeRecipientRow(QStringLiteral("Cci"), m_bcc, QStringLiteral("Ajouter des destinataires en copie cachée"));

    QWidget *subjectRow = new QWidget;
    QHBoxLayout *subjectLayout = new QHBoxLayout(subjectRow);
    subjectLayout->setContentsMargins(20, 0, 20, 0);
    QLabel *subjectLabel = new QLabel(QStringLiteral("Objet"));
    subjectLabel->setFixedWidth(42);
    subjectLabel->setStyleSheet("color:#68777D; font-size:13px; background:transparent;");
    m_subject = new QLineEdit;
    m_subject->setObjectName("mailField");
    m_subject->setPlaceholderText(QStringLiteral("Ajouter un objet"));
    subjectLayout->addWidget(subjectLabel);
    subjectLayout->addWidget(m_subject, 1);
    root->addWidget(subjectRow);

    QWidget *toolbar = new QWidget;
    QHBoxLayout *tools = new QHBoxLayout(toolbar);
    tools->setContentsMargins(20, 10, 20, 4);
    tools->setSpacing(7);
    auto addFormatButton = [&](const QString &text, const QString &tooltip,
                               const QTextCharFormat &format) {
        QPushButton *button = new QPushButton(text);
        button->setObjectName("mailTool");
        button->setToolTip(tooltip);
        connect(button, &QPushButton::clicked, this, [this, format]() {
            m_body->mergeCurrentCharFormat(format);
            m_body->setFocus();
        });
        tools->addWidget(button);
    };
    QTextCharFormat bold; bold.setFontWeight(QFont::Bold);
    QTextCharFormat italic; italic.setFontItalic(true);
    QTextCharFormat underline; underline.setFontUnderline(true);
    addFormatButton(QStringLiteral("B"), QStringLiteral("Gras"), bold);
    addFormatButton(QStringLiteral("I"), QStringLiteral("Italique"), italic);
    addFormatButton(QStringLiteral("U"), QStringLiteral("Souligné"), underline);
    tools->addSpacing(8);
    QPushButton *attachButton = new QPushButton(QStringLiteral("📎 Joindre un fichier"));
    attachButton->setObjectName("mailTool");
    connect(attachButton, &QPushButton::clicked, this, [this]() { addAttachments(); });
    tools->addWidget(attachButton);
    QPushButton *removeButton = new QPushButton(QStringLiteral("Retirer"));
    removeButton->setObjectName("mailTool");
    connect(removeButton, &QPushButton::clicked, this, [this]() { removeSelectedAttachment(); });
    tools->addWidget(removeButton);
    tools->addStretch();
    root->addWidget(toolbar);

    m_body = new QTextEdit;
    m_body->setObjectName("mailBody");
    m_body->setAcceptRichText(true);
    m_body->setPlaceholderText(QStringLiteral("Rédigez votre message…"));
    m_body->setHtml(initialBody.isEmpty() ? QString() : initialBody.toHtmlEscaped().replace("\n", "<br>"));
    root->addWidget(m_body, 1);

    QWidget *attachmentPanel = new QWidget;
    QVBoxLayout *attachmentLayout = new QVBoxLayout(attachmentPanel);
    attachmentLayout->setContentsMargins(20, 2, 20, 4);
    attachmentLayout->setSpacing(3);
    m_attachmentInfo = new QLabel;
    m_attachmentInfo->setObjectName("mailMuted");
    attachmentLayout->addWidget(m_attachmentInfo);
    m_attachments = new QListWidget;
    m_attachments->setObjectName("mailFiles");
    m_attachments->setMaximumHeight(84);
    m_attachments->hide();
    attachmentLayout->addWidget(m_attachments);
    root->addWidget(attachmentPanel);

    QWidget *footer = new QWidget;
    QHBoxLayout *footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(20, 10, 20, 0);
    m_status = new QLabel;
    m_status->setObjectName("mailMuted");
    footerLayout->addWidget(m_status, 1);
    QPushButton *sendButton = new QPushButton(QStringLiteral("➤  Envoyer"));
    sendButton->setObjectName("mailSend");
    sendButton->setCursor(Qt::PointingHandCursor);
    connect(sendButton, &QPushButton::clicked, this, [this]() {
        if (m_sending) return;
        const bool ok = sendMessage();
        QString text = m_status->text();
        text.remove(QRegularExpression(QStringLiteral("^[\\x{2714}\\x{2718}]\\s*")));
        if (ok) {
            QMessageBox::information(this, QStringLiteral("ANIWORLD — Message envoyé"), text);
            accept();   // ferme la fenetre du mail
        } else {
            QMessageBox::critical(this, QStringLiteral("ANIWORLD — Erreur d'envoi"), text);
        }
    });
    QPushButton *closeButton = new QPushButton(QStringLiteral("Fermer"));
    closeButton->setObjectName("mailTool");
    connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);
    QPushButton *verifyButton = new QPushButton(QStringLiteral("Vérifier"));
    verifyButton->setObjectName("mailTool");
    verifyButton->setToolTip(QStringLiteral("Vérifie la connexion SMTP du compte sans envoyer de message."));
    connect(verifyButton, &QPushButton::clicked, this, [this]() { verifyConnection(); });
    footerLayout->addWidget(sendButton);
    footerLayout->addWidget(verifyButton);
    footerLayout->addWidget(closeButton);
    root->addWidget(footer);

    m_to->setText(initialTo);
    m_subject->setText(initialSubject);
    m_body->setFocus();
    refreshAttachmentInfo();
    QTimer::singleShot(400, this, [this]() { verifyConnection(); });   // verification automatique a l'ouverture
}

void GmailComposerDialog::addAttachments()
{
    const QStringList paths = QFileDialog::getOpenFileNames(
        this, QStringLiteral("Joindre des fichiers"), QString(),
        QStringLiteral("Tous les fichiers (*.*);;Documents PDF (*.pdf);;Images (*.png *.jpg *.jpeg);;Documents Word (*.doc *.docx)"));
    if (paths.isEmpty()) return;

    for (const QString &path : paths) {
        if (!m_attachmentPaths.contains(path)) m_attachmentPaths.append(path);
    }
    m_attachments->clear();
    for (const QString &path : m_attachmentPaths) {
        const QFileInfo info(path);
        m_attachments->addItem(QStringLiteral("📎  %1   (%2 Ko)")
                                   .arg(info.fileName())
                                   .arg((info.size() + 1023) / 1024));
    }
    m_attachments->setVisible(!m_attachmentPaths.isEmpty());
    refreshAttachmentInfo();
}

void GmailComposerDialog::removeSelectedAttachment()
{
    const int row = m_attachments->currentRow();
    if (row < 0 || row >= m_attachmentPaths.size()) return;
    m_attachmentPaths.removeAt(row);
    m_attachments->takeItem(row);
    m_attachments->setVisible(!m_attachmentPaths.isEmpty());
    refreshAttachmentInfo();
}

void GmailComposerDialog::refreshAttachmentInfo()
{
    if (m_attachmentPaths.isEmpty()) {
        m_attachmentInfo->setText(QString());
        return;
    }
    qint64 totalBytes = 0;
    for (const QString &path : m_attachmentPaths) totalBytes += QFileInfo(path).size();
    m_attachmentInfo->setText(QStringLiteral("%1 pièce(s) jointe(s) — %2 Mo au total")
                                  .arg(m_attachmentPaths.size())
                                  .arg(totalBytes / (1024.0 * 1024.0), 0, 'f', 2));
}

bool GmailComposerDialog::parseRecipients(const QString &text, QStringList *recipients,
                                          QString *error) const
{
    if (recipients) recipients->clear();
    if (text.trimmed().isEmpty()) return true;

    static const QRegularExpression emailPattern(
        R"(^[A-Z0-9.!#$%&'*+/=?^_`{|}~-]+@[A-Z0-9](?:[A-Z0-9-]*[A-Z0-9])?(?:\.[A-Z0-9](?:[A-Z0-9-]*[A-Z0-9])?)+$)",
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression insideAngles(
        R"(^\s*[^<>]*<\s*([^<>]+)\s*>\s*$)");

    const QStringList parts = text.split(QRegularExpression(QStringLiteral("[,;\\n]+")),
                                         Qt::SkipEmptyParts);
    QStringList parsed;
    for (const QString &part : parts) {
        const QString value = part.trimmed();
        const auto angleMatch = insideAngles.match(value);
        const QString candidate = angleMatch.hasMatch()
            ? angleMatch.captured(1).trimmed() : value;
        const auto emailMatch = emailPattern.match(candidate);
        if (!emailMatch.hasMatch() || emailMatch.capturedLength() != candidate.size()) {
            if (error) {
                *error = QStringLiteral("Adresse e-mail invalide : %1").arg(value);
            }
            if (recipients) recipients->clear();
            return false;
        }
        parsed.append(candidate);
    }

    if (recipients) *recipients = cleanEmailList(parsed);
    return true;
}

QString GmailComposerDialog::parseSenderAddress(QString *error) const
{
    const QString email = GmailSmtpClient::senderEmail();
    if (email.isEmpty() && error) *error = QStringLiteral("Aucun compte expéditeur défini dans mailconfig.h.");
    return email;
}

void GmailComposerDialog::verifyConnection()
{
    if (m_sending) return;
    m_sending = true;
    struct Reset { bool &f; ~Reset() { f = false; } } resetSending{m_sending};

    if (!GmailSmtpClient::isPasswordSet()) {
        m_status->setText(QStringLiteral("✘ Mot de passe SMTP non défini : ouvrez mailconfig.h et renseignez kSmtpAppPassword."));
        return;
    }
    m_status->setText(QStringLiteral("Vérification du compte %1…").arg(GmailSmtpClient::senderEmail()));
    qApp->processEvents();
    GmailSmtpClient smtp;
    QString error;
    if (smtp.verify(&error))
        m_status->setText(QStringLiteral("✔ Compte %1 vérifié : connexion SMTP réussie.").arg(GmailSmtpClient::senderEmail()));
    else
        m_status->setText(QStringLiteral("✘ %1").arg(error));
}

bool GmailComposerDialog::sendMessage()
{
    if (m_sending) return false;
    QString senderError;
    m_sender = parseSenderAddress(&senderError);
    if (!senderError.isEmpty()) {
        m_status->setText(senderError);
        m_from->setFocus();
        return false;
    }
    QStringList to;
    QStringList cc;
    QStringList bcc;
    QString recipientError;
    if (!parseRecipients(m_to->text(), &to, &recipientError)) {
        m_status->setText(recipientError);
        m_to->setFocus();
        return false;
    }
    if (!parseRecipients(m_cc->text(), &cc, &recipientError)) {
        m_status->setText(recipientError);
        m_cc->setFocus();
        return false;
    }
    if (!parseRecipients(m_bcc->text(), &bcc, &recipientError)) {
        m_status->setText(recipientError);
        m_bcc->setFocus();
        return false;
    }

    if (to.isEmpty()) {
        m_status->setText(QStringLiteral("Ajoutez au moins une adresse e-mail valide dans le champ À."));
        m_to->setFocus();
        return false;
    }

    qint64 totalSize = 0;
    for (const QString &path : m_attachmentPaths) {
        const QFileInfo info(path);
        if (!info.exists() || !info.isFile()) {
            m_status->setText(QStringLiteral("Pièce jointe introuvable : %1").arg(info.fileName()));
            return false;
        }
        totalSize += info.size();
    }
    if (totalSize > 20 * 1024 * 1024) {
        m_status->setText(QStringLiteral("Les pièces jointes dépassent la limite de 20 Mo."));
        return false;
    }

    m_sending = true;
    struct Reset { bool &f; ~Reset() { f = false; } } resetSending{m_sending};

    QString error;
    m_status->setText(QStringLiteral("Envoi en cours…"));
    qApp->processEvents();
    if (!sendSmtpMessage(to, cc, bcc, &error)) {
        m_status->setText(QStringLiteral("✘ Échec de l'envoi : %1").arg(error));
        return false;
    }

    m_status->setText(QStringLiteral("✔ Message envoyé avec succès à : %1").arg(to.join(QStringLiteral(", "))));
    return true;
}

bool GmailComposerDialog::sendSmtpMessage(const QStringList &to,
                                          const QStringList &cc,
                                          const QStringList &bcc,
                                          QString *error)
{
    const QString boundary = QStringLiteral("----ANIWORLD-%1")
        .arg(QString::number(QDateTime::currentMSecsSinceEpoch(), 16));
    QByteArray message;
    message += "From: " + encodedHeader(GmailSmtpClient::senderName()).toUtf8()
               + " <" + m_sender.toUtf8() + ">\r\n";
    message += "To: " + to.join(QStringLiteral(", ")).toUtf8() + "\r\n";
    if (!cc.isEmpty()) message += "Cc: " + cc.join(QStringLiteral(", ")).toUtf8() + "\r\n";
    if (!bcc.isEmpty()) message += "Bcc: " + bcc.join(QStringLiteral(", ")).toUtf8() + "\r\n";
    message += "Subject: " + encodedHeader(m_subject->text()).toUtf8() + "\r\n";
    message += "MIME-Version: 1.0\r\n";
    message += "Content-Type: multipart/mixed; boundary=\"" + boundary.toUtf8() + "\"\r\n\r\n";
    message += "--" + boundary.toUtf8() + "\r\n";
    message += "Content-Type: text/html; charset=UTF-8\r\n";
    message += "Content-Transfer-Encoding: base64\r\n\r\n";
    message += base64Wrapped(m_body->toHtml().toUtf8());

    for (const QString &path : m_attachmentPaths) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            if (error) *error = QStringLiteral("Impossible de lire la pièce jointe : %1").arg(path);
            return false;
        }
        const QByteArray data = file.readAll();
        const QString fileName = QFileInfo(path).fileName();
        const QByteArray encodedName = QUrl::toPercentEncoding(fileName);
        message += "--" + boundary.toUtf8() + "\r\n";
        message += "Content-Type: application/octet-stream; name*=UTF-8''" + encodedName + "\r\n";
        message += "Content-Transfer-Encoding: base64\r\n";
        message += "Content-Disposition: attachment; filename*=UTF-8''" + encodedName + "\r\n\r\n";
        message += base64Wrapped(data);
    }
    message += "--" + boundary.toUtf8() + "--\r\n";

    QStringList allRecipients = to + cc + bcc;
    allRecipients.removeDuplicates();
    GmailSmtpClient smtp;
    return smtp.send(message, m_sender, allRecipients, error);
}
