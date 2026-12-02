# Rappels par e-mail (Brevo) — remplace les SMS

Les rappels de vaccin, de rendez-vous, « rendez-vous manqué » et les alertes de la Veille sanitaire partent maintenant
par **e-mail** (API transactionnelle Brevo, gratuite : 300 e-mails/jour). L'ancien envoi par SMS (`smsservice.*`)
reste dans le projet mais n'est plus utilisé.

## Configuration (jamais dans le code, jamais sur GitHub)
Variables d'environnement (Qt Creator : Projets > Run > Environnement d'exécution) :

| Variable | Rôle |
|---|---|
| `ANIWORLD_BREVO_KEY` | clé API Brevo (SMTP & API > Clés API) |
| `ANIWORLD_EMAIL_FROM` | adresse expéditrice **validée dans Brevo** (Expéditeurs) |
| `ANIWORLD_EMAIL_FROM_NAME` | (facultatif) nom affiché, défaut « ANIWORLD » |
| `ANIWORLD_EMAIL_TEST_TO` | (facultatif) adresse de test : tous les e-mails lui sont envoyés, jamais aux vrais propriétaires |

Sans clé ou sans expéditeur : mode **SIMULATION** (rien n'est envoyé, l'application l'indique, jamais présenté comme réussi).

## Base de données
L'e-mail du propriétaire est enregistré dans `MEDICAL.EMAIL` **si la colonne existe** (script `ajouter_colonne_email.sql`,
à valider par l'équipe : l'application ne modifie pas la base toute seule). Sans la colonne, les e-mails restent en mémoire
jusqu'à la fermeture. L'ancienne colonne `TELEPHONE` n'est pas touchée.
