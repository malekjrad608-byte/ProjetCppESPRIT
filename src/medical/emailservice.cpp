#include "emailservice.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QLocale>

EmailService::EmailService(QObject *parent) : QObject(parent)
{
    m_key      = qEnvironmentVariable("ANIWORLD_BREVO_KEY").trimmed();
    m_from     = normalizeEmail(qEnvironmentVariable("ANIWORLD_EMAIL_FROM"));
    m_fromName = qEnvironmentVariable("ANIWORLD_EMAIL_FROM_NAME").trimmed();
    if (m_fromName.isEmpty())
        m_fromName = QStringLiteral("ANIWORLD");
}

QString EmailService::manque() const
{
    QStringList m;
    if (m_key.isEmpty())  m << "ANIWORLD_BREVO_KEY (clé API Brevo)";
    if (m_from.isEmpty()) m << "ANIWORLD_EMAIL_FROM (adresse expéditrice validée dans Brevo)";
    return m.join(" et ");
}

QString EmailService::normalizeEmail(const QString &raw)
{
    const QString e = raw.trimmed().toLower();
    static const QRegularExpression re(QStringLiteral("^[a-z0-9._%+\\-]+@[a-z0-9\\-]+(\\.[a-z0-9\\-]+)*\\.[a-z]{2,}$"));
    return (e.size() <= 100 && re.match(e).hasMatch()) ? e : QString();
}

// ---------------------------------------------------------------- contenus
QString EmailService::composeReminder(const Vaccination &v)
{
    const QString date = QLocale(QLocale::French).toString(v.dateRappel, "dd/MM/yyyy");
    const QString vaccin = v.nomVaccin.section('(', 0, 0).trimmed();
    const int d = v.joursRestants();
    if (d < 0)
        return QString::fromUtf8("Le rappel de vaccin « %1 » de %2 était prévu le %3 : il est en retard.\n"
                                 "Merci de nous contacter pour prendre rendez-vous.")
                .arg(vaccin, v.nomAnimal, date);
    return QString::fromUtf8("Le rappel de vaccin « %1 » de %2 est à faire avant le %3.\n"
                             "Merci de nous contacter pour prendre rendez-vous.")
            .arg(vaccin, v.nomAnimal, date);
}

static QString detailsRdv(const RendezVous &r)
{
    QString d = QString::fromUtf8("Animal : %1").arg(r.nomAnimal);
    if (!r.idAnimal.trimmed().isEmpty())
        d += QString(" (%1)").arg(r.idAnimal.trimmed());
    if (!r.proprietaire.trimmed().isEmpty())
        d += QString::fromUtf8("\nPropriétaire : %1").arg(r.proprietaire.trimmed());
    if (!r.motif.trimmed().isEmpty())
        d += QString::fromUtf8("\nMotif : %1").arg(r.motif.trimmed());
    return d;
}

QString EmailService::composeRdvRappel(const RendezVous &r)
{
    const QLocale fr(QLocale::French);
    const int jours = QDate::currentDate().daysTo(r.dateRdv.date());
    const QString quand = jours <= 0 ? QString::fromUtf8("aujourd'hui") : QString::fromUtf8("demain");
    return QString::fromUtf8("Rappel : vous avez un rendez-vous %1.\n\n%2\nDate : %3 à %4")
            .arg(quand, detailsRdv(r), fr.toString(r.dateRdv.date(), "dd/MM/yyyy"), fr.toString(r.dateRdv.time(), "HH:mm"));
}

QString EmailService::composeRdvManque(const RendezVous &r)
{
    const QLocale fr(QLocale::French);
    const int retard = r.dateRdv.date().daysTo(QDate::currentDate());
    return QString::fromUtf8("Le rendez-vous prévu le %1 à %2 est dépassé (%3 jour%4 de retard).\n\n%5\n\n"
                             "Merci de nous contacter pour fixer un nouveau rendez-vous.")
            .arg(fr.toString(r.dateRdv.date(), "dd/MM/yyyy"), fr.toString(r.dateRdv.time(), "HH:mm"))
            .arg(retard).arg(retard > 1 ? "s" : "", detailsRdv(r));
}

QString EmailService::sujetPour(const QString &reference)
{
    if (reference.startsWith("RDV|"))
        return reference.endsWith("|M") ? QString::fromUtf8("ANIWORLD — Rendez-vous manqué")
                                        : QString::fromUtf8("ANIWORLD — Rappel de rendez-vous");
    if (reference.startsWith("VEILLE|"))
        return QString::fromUtf8("ANIWORLD — Information sanitaire");
    return QString::fromUtf8("ANIWORLD — Rappel de vaccin");
}

// ---------------------------------------------------------------- envoi (Brevo)
void EmailService::send(const QString &adresse, const QString &text, const QString &reference)
{
    QString to = normalizeEmail(adresse);
    // Adresse de test (démonstration) : si ANIWORLD_EMAIL_TEST_TO est défini, TOUS les e-mails partent vers elle
    // (jamais vers les vrais propriétaires). L'envoi reste réel.
    const QString test = normalizeEmail(qEnvironmentVariable("ANIWORLD_EMAIL_TEST_TO"));
    const bool redirige = !test.isEmpty() && !to.isEmpty();
    if (redirige)
        to = test;
    if (to.isEmpty()) {
        QTimer::singleShot(0, this, [this, reference]() {
            emit finished(reference, false, false, QString::fromUtf8("Adresse e-mail invalide ou manquante"));
        });
        return;
    }

    QString sujet = sujetPour(reference);
    QString corps = QString::fromUtf8("Bonjour,\n\n%1\n\nCordialement,\nClinique vétérinaire ANIWORLD").arg(text);
    if (redirige) {
        sujet = QString::fromUtf8("[TEST] ") + sujet;
        corps = QString::fromUtf8("[Message de test : le destinataire réel était %1]\n\n").arg(normalizeEmail(adresse)) + corps;
    }

    if (!isConfigured()) {
        // Pas de passerelle configurée : on n'envoie RIEN et on ne prétend pas avoir envoyé.
        QTimer::singleShot(0, this, [this, reference, to, sujet, text]() {
            emit finished(reference, true, true,
                          QString::fromUtf8("SIMULATION vers %1 (%2) : %3").arg(to, sujet, text));
        });
        return;
    }

    QJsonObject expediteur;
    expediteur.insert("name", m_fromName);
    expediteur.insert("email", m_from);
    QJsonObject destinataire;
    destinataire.insert("email", to);
    QJsonObject json;
    json.insert("sender", expediteur);
    json.insert("to", QJsonArray { destinataire });
    json.insert("subject", sujet);
    json.insert("textContent", corps);

    QNetworkRequest req(QUrl(QStringLiteral("https://api.brevo.com/v3/smtp/email")));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("accept", "application/json");
    req.setRawHeader("api-key", m_key.toUtf8());
    const QString key = reference + "|" + to;
    if (m_pending.contains(key)) return;
    m_pending.insert(key);
    QNetworkReply *reply = m_nam.post(req, QJsonDocument(json).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, reference, redirige, key]() {
        m_pending.remove(key);
        const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray data = reply->readAll();
        const QJsonObject o = QJsonDocument::fromJson(data).object();
        const bool ok = http >= 200 && http < 300 && !o.value("messageId").toString().isEmpty();
        QString info;
        if (ok) {
            info = QString::fromUtf8("E-mail envoyé (Brevo)") + (redirige ? QString::fromUtf8(" à l'adresse de test") : QString());
        } else {
            info = o.value("message").toString();
            if (info.isEmpty())
                info = reply->errorString();
            info += QString(" [HTTP %1]").arg(http);
        }
        reply->deleteLater();
        emit finished(reference, ok, false, info);
    });
}
