#ifndef SMSSERVICE_H
#define SMSSERVICE_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QString>

#include "vaccination.h"
#include "appointment.h"

// Envoi de SMS aux propriétaires (rappels vaccinaux).
//
// Passerelle : API REST Twilio. Les identifiants ne sont JAMAIS écrits dans le code,
// ils sont lus dans des variables d'environnement :
//     ANIWORLD_SMS_SID    (Account SID)
//     ANIWORLD_SMS_TOKEN  (Auth Token)
//     ANIWORLD_SMS_FROM   (numéro expéditeur Twilio, ex: +1415...)
//   OU, si Twilio n'est pas disponible dans votre pays (ex. Tunisie), la passerelle SMS.to :
//     ANIWORLD_SMSTO_KEY     (clé API SMS.to)
//     ANIWORLD_SMSTO_SENDER  (facultatif : sender_id ; absent = valeur par défaut du compte)
//   Si les deux sont définis, Twilio est utilisé en priorité.
//     ANIWORLD_SMS_TEST_TO (facultatif) : numéro de test ; s'il existe, tous les SMS lui sont envoyés
// Si elles sont absentes : mode SIMULATION (rien n'est envoyé, le message est seulement affiché).
class SmsService : public QObject
{
    Q_OBJECT
public:
    explicit SmsService(QObject *parent = nullptr);

    bool twilioConfigured() const { return !m_sid.isEmpty() && !m_token.isEmpty() && !m_from.isEmpty(); }
    bool smsToConfigured() const { return !m_smsToKey.isEmpty(); }
    bool isConfigured() const { return twilioConfigured() || smsToConfigured(); }
    QString providerName() const { return twilioConfigured() ? "Twilio" : (smsToConfigured() ? "SMS.to" : QString()); }

    // reference = identifiant renvoyé tel quel dans le signal (ici l'ID du vaccin)
    void send(const QString &phone, const QString &text, const QString &reference);

    // "20 123 456" -> "+21620123456" ; renvoie "" si le numéro est invalide
    static QString normalizePhone(const QString &raw);
    static QString composeReminder(const Vaccination &v);
    static QString composeRdvRappel(const RendezVous &r);   // SMS la veille / le jour du rendez-vous
    static QString composeRdvManque(const RendezVous &r);   // SMS si l'animal n'est pas venu

signals:
    // simulated = true : aucun SMS réel n'est parti
    void finished(const QString &reference, bool ok, bool simulated, const QString &info);

private:
    QNetworkAccessManager m_nam;
    QString m_sid, m_token, m_from;
    QString m_smsToKey, m_smsToSender;
};

#endif // SMSSERVICE_H
