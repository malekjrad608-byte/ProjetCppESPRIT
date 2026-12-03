#ifndef EMAILSERVICE_H
#define EMAILSERVICE_H

#include <QObject>
#include <QSet>
#include <QNetworkAccessManager>
#include <QString>

#include "vaccination.h"
#include "appointment.h"

// Envoi d'e-mails aux propriétaires (rappels vaccinaux, rendez-vous, veille sanitaire).
//
// Passerelle : API REST Brevo (brevo.com, ex-Sendinblue), e-mails transactionnels.
// Les identifiants ne sont JAMAIS écrits dans le code ; ils sont lus dans des variables d'environnement :
//     ANIWORLD_BREVO_KEY       clé API Brevo (SMTP & API > Clés API)
//     ANIWORLD_EMAIL_FROM      adresse expéditrice, VALIDÉE dans Brevo (Expéditeurs)
//     ANIWORLD_EMAIL_FROM_NAME (facultatif) nom affiché ; défaut « ANIWORLD »
//     ANIWORLD_EMAIL_TEST_TO   (facultatif) adresse de test : si elle existe, TOUS les e-mails lui sont envoyés
//                              (jamais aux vrais propriétaires) — pratique pour la démonstration.
// Si la clé ou l'expéditeur manque : mode SIMULATION (rien n'est envoyé, jamais présenté comme un envoi réussi).
class EmailService : public QObject
{
    Q_OBJECT
public:
    explicit EmailService(QObject *parent = nullptr);

    bool isConfigured() const { return !m_key.isEmpty() && !m_from.isEmpty(); }
    QString providerName() const { return isConfigured() ? QStringLiteral("Brevo") : QString(); }
    QString manque() const;                               // ce qui manque pour être configuré (message pour l'utilisateur)

    // reference = identifiant renvoyé tel quel dans le signal (ID du vaccin, "RDV|id|R", ...)
    void send(const QString &adresse, const QString &text, const QString &reference);

    // " Nom@Domaine.com " -> "nom@domaine.com" ; renvoie "" si l'adresse est invalide
    static QString normalizeEmail(const QString &raw);
    static QString composeReminder(const Vaccination &v);
    static QString composeRdvRappel(const RendezVous &r);   // la veille / le jour du rendez-vous
    static QString composeRdvManque(const RendezVous &r);   // l'animal n'est pas venu
    static QString sujetPour(const QString &reference);

signals:
    // simulated = true : aucun e-mail réel n'est parti
    void finished(const QString &reference, bool ok, bool simulated, const QString &info);

private:
    QSet<QString> m_pending;
    QNetworkAccessManager m_nam;
    QString m_key, m_from, m_fromName;
};

#endif // EMAILSERVICE_H
