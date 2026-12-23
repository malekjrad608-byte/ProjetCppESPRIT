#include "smsservice.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>

SmsService::SmsService(QObject *parent) : QObject(parent)
{
    m_sid   = qEnvironmentVariable("ANIWORLD_SMS_SID");
    m_token = qEnvironmentVariable("ANIWORLD_SMS_TOKEN");
    m_from  = qEnvironmentVariable("ANIWORLD_SMS_FROM");
    m_smsToKey    = qEnvironmentVariable("ANIWORLD_SMSTO_KEY").trimmed();
    m_smsToSender = qEnvironmentVariable("ANIWORLD_SMSTO_SENDER").trimmed();
}

QString SmsService::normalizePhone(const QString &raw)
{
    QString digits;
    for (const QChar &c : raw)
        if (c.isDigit())
            digits.append(c);
    const bool international = raw.trimmed().startsWith('+') || raw.trimmed().startsWith("00");

    if (raw.trimmed().startsWith("00") && digits.startsWith("00"))
        digits.remove(0, 2);
    if (international)
        return digits.size() >= 8 ? "+" + digits : QString();
    if (digits.size() == 8)                                   // numéro tunisien local
        return "+216" + digits;
    if (digits.size() == 11 && digits.startsWith("216"))
        return "+" + digits;
    return QString();
}

QString SmsService::composeReminder(const Vaccination &v)
{
    const QString date = QLocale(QLocale::French).toString(v.dateRappel, "dd/MM/yyyy");
    const QString vaccin = v.nomVaccin.section('(', 0, 0).trimmed();   // nom court : le SMS reste dans 160 caractères
    const int d = v.joursRestants();
    if (d < 0)
        return QString("ANIWORLD : le rappel de vaccin %1 de %2 etait prevu le %3 (en retard). "
                       "Merci de nous contacter pour prendre rendez-vous.")
                .arg(vaccin, v.nomAnimal, date);
    return QString("ANIWORLD : le rappel de vaccin %1 de %2 est a faire avant le %3. "
                   "Merci de nous contacter pour prendre rendez-vous.")
            .arg(vaccin, v.nomAnimal, date);
}

// Données du rendez-vous pour le SMS : animal (réf.), propriétaire, motif (texte sans accents : reste dans 160 caractères)
static QString detailsRdv(const RendezVous &r)
{
    QString d = r.nomAnimal;
    if (!r.idAnimal.trimmed().isEmpty())
        d += QString(" (%1)").arg(r.idAnimal.trimmed());
    if (!r.proprietaire.trimmed().isEmpty())
        d += QString(", proprio %1").arg(r.proprietaire.trimmed());
    if (!r.motif.trimmed().isEmpty())
        d += QString(", motif : %1").arg(r.motif.trimmed().left(30));
    return d;
}

// RDV proche (aujourd'hui ou demain)
QString SmsService::composeRdvRappel(const RendezVous &r)
{
    const QLocale fr(QLocale::French);
    const int jours = QDate::currentDate().daysTo(r.dateRdv.date());
    const QString quand = jours <= 0 ? "AUJOURD'HUI" : "DEMAIN";
    return QString("ANIWORLD RAPPEL RDV %1 : %2. Le %3 a %4.")
            .arg(quand, detailsRdv(r), fr.toString(r.dateRdv.date(), "dd/MM/yyyy"), fr.toString(r.dateRdv.time(), "HH:mm"));
}

// RDV dépassé (l'animal n'est pas venu)
QString SmsService::composeRdvManque(const RendezVous &r)
{
    const QLocale fr(QLocale::French);
    const int retard = r.dateRdv.date().daysTo(QDate::currentDate());
    return QString("ANIWORLD RDV DEPASSE (%1 jour%2 de retard) : %3. Prevu le %4 a %5. Merci de nous contacter pour un nouveau RDV.")
            .arg(retard).arg(retard > 1 ? "s" : "", detailsRdv(r),
                 fr.toString(r.dateRdv.date(), "dd/MM/yyyy"), fr.toString(r.dateRdv.time(), "HH:mm"));
}

void SmsService::send(const QString &phone, const QString &text, const QString &reference)
{
    QString to = normalizePhone(phone);
    // Numéro de test (démonstration) : si ANIWORLD_SMS_TEST_TO est défini, TOUS les SMS partent vers ce numéro
    // (jamais vers les vrais propriétaires). Aucune simulation : l'envoi Twilio reste réel.
    const QString test = normalizePhone(qEnvironmentVariable("ANIWORLD_SMS_TEST_TO"));
    const bool redirige = !test.isEmpty() && !to.isEmpty();
    if (redirige)
        to = test;
    if (to.isEmpty()) {
        QTimer::singleShot(0, this, [this, reference]() {
            emit finished(reference, false, false, "Numéro de téléphone invalide");
        });
        return;
    }

    if (!isConfigured()) {
        QTimer::singleShot(0, this, [this, reference, to, text]() {
            emit finished(reference, true, true,
                          QString("SIMULATION vers %1 : %2").arg(to, text));
        });
        return;
    }

    if (!twilioConfigured()) {
        // Passerelle SMS.to : POST https://api.sms.to/sms/send, en-tête "Authorization: Bearer <clé>", corps JSON
        QJsonObject corps;
        corps.insert("message", text);
        corps.insert("to", to);
        if (!m_smsToSender.isEmpty())
            corps.insert("sender_id", m_smsToSender);

        QNetworkRequest reqTo(QUrl("https://api.sms.to/sms/send"));
        reqTo.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        reqTo.setRawHeader("Authorization", "Bearer " + m_smsToKey.toUtf8());

        QNetworkReply *rep = m_nam.post(reqTo, QJsonDocument(corps).toJson(QJsonDocument::Compact));
        connect(rep, &QNetworkReply::finished, this, [this, rep, reference, redirige]() {
            const QByteArray data = rep->readAll();
            const QJsonObject o = QJsonDocument::fromJson(data).object();
            // Succès = réponse HTTP 2xx et aucun "success": false dans la réponse (on n'affiche jamais un succès non confirmé)
            bool ok = rep->error() == QNetworkReply::NoError;
            if (ok && o.contains("success") && !o.value("success").toBool(true))
                ok = false;
            QString info = ok ? (redirige ? QString("SMS envoyé (SMS.to) au numéro de test") : QString("SMS envoyé (SMS.to)"))
                              : rep->errorString();
            if (!ok) {
                for (const char *cle : {"message", "error", "errors"})
                    if (o.contains(cle) && !o.value(cle).toVariant().toString().isEmpty()) {
                        info = o.value(cle).toVariant().toString();
                        break;
                    }
            }
            rep->deleteLater();
            emit finished(reference, ok, false, info);
        });
        return;
    }

    const QUrl url(QString("https://api.twilio.com/2010-04-01/Accounts/%1/Messages.json").arg(m_sid));
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader("Authorization", "Basic " + (m_sid + ":" + m_token).toUtf8().toBase64());

    auto enc = [](const QString &s) { return QUrl::toPercentEncoding(s); };
    const QByteArray body = "To=" + enc(to) + "&From=" + enc(m_from) + "&Body=" + enc(text);

    QNetworkReply *reply = m_nam.post(req, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, reference, redirige]() {
        const QByteArray data = reply->readAll();
        const bool ok = reply->error() == QNetworkReply::NoError;
        QString info = ok ? (redirige ? QString("SMS envoyé au numéro de test") : QString("SMS envoyé")) : reply->errorString();
        if (!ok) {
            const QJsonObject o = QJsonDocument::fromJson(data).object();
            if (o.contains("message"))
                info = o.value("message").toString();
        }
        reply->deleteLater();
        emit finished(reference, ok, false, info);
    });
}
