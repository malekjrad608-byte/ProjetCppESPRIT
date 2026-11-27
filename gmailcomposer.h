#ifndef GMAILCOMPOSER_H
#define GMAILCOMPOSER_H

#include "mailconfig.h"
#include <QDialog>
#include <QStringList>

class QLineEdit;
class QTextEdit;
class QListWidget;
class QLabel;

class GmailComposerDialog : public QDialog
{
public:
    explicit GmailComposerDialog(const QStringList &contacts,
                                 const QString &initialTo = QString(),
                                 const QString &initialSubject = QString(),
                                 const QString &initialBody = QString(),
                                 QWidget *parent = nullptr);

private:
    QLineEdit *m_from = nullptr;
    QLineEdit *m_to = nullptr;
    QLineEdit *m_cc = nullptr;
    QLineEdit *m_bcc = nullptr;
    QLineEdit *m_subject = nullptr;
    QTextEdit *m_body = nullptr;
    QListWidget *m_attachments = nullptr;
    QLabel *m_attachmentInfo = nullptr;
    QLabel *m_status = nullptr;
    QStringList m_attachmentPaths;
    QStringList m_contacts;
    QString m_senderEmail = QString::fromUtf8(kGmailSender);

    void buildUi(const QString &initialTo, const QString &initialSubject,
                 const QString &initialBody);
    void addAttachments();
    void removeSelectedAttachment();
    bool sendMessage();
    bool sendGmailApiMessage(const QStringList &to, const QStringList &cc,
                             const QStringList &bcc, QString *error);
    QStringList parseRecipients(const QString &text) const;
    void refreshAttachmentInfo();
};

#endif // GMAILCOMPOSER_H
