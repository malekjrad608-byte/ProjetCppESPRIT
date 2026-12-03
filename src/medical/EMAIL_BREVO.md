# Rappels médicaux par e-mail

Les rappels vaccinaux, les rendez-vous et la veille sanitaire proposent un envoi par e-mail. Le menu **Fichier → Notifications par SMS** donne accès aux envois par téléphone.

## Configuration (jamais dans le code, jamais sur GitHub)
Variables d'environnement (Qt Creator : Projets > Run > Environnement d'exécution) :

| Variable | Rôle |
|---|---|
| `ANIWORLD_BREVO_KEY` | clé API Brevo (SMTP & API > Clés API) |
| `ANIWORLD_EMAIL_FROM` | adresse expéditrice **validée dans Brevo** (Expéditeurs) |
| `ANIWORLD_EMAIL_FROM_NAME` | (facultatif) nom affiché, défaut « ANIWORLD » |
| `ANIWORLD_EMAIL_TEST_TO` | (facultatif) adresse de test : tous les e-mails lui sont envoyés, jamais aux vrais propriétaires |

Sans clé ou sans expéditeur : mode **SIMULATION** (rien n'est envoyé, l'application l'indique, jamais présenté comme réussi).

## Stockage des contacts

En SQLite, le dossier conserve le téléphone et l’e-mail. En Oracle, le dossier utilise MEDICAL.EMAIL si cette colonne existe, sinon il conserve son contact sur le poste. Les nouveaux rendez-vous et rappels vaccinaux conservent leur adresse de destination dans les colonnes de rappels Oracle existantes.
