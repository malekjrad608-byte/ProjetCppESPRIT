#ifndef MAILCONFIG_H
#define MAILCONFIG_H

// ============================================================
//  CONFIGURATION SMTP DE L'APPLICATION ANIWORLD
//  >>> C'EST ICI QU'ON CHANGE LE MOT DE PASSE SMTP <<<
// ============================================================

// Compte Gmail expediteur.
static const char *const kSmtpUser = "ANIWORLD440@gmail.com";

// MOT DE PASSE D'APPLICATION Gmail (16 lettres, avec ou sans espaces).
// Ce n'est PAS le mot de passe normal du compte. Voir GUIDE_SMTP.txt.
// Exemple : "abcd efgh ijkl mnop"
static const char *const kSmtpAppPassword = "rcci lrsb pyyb adqf";

// Nom affiche chez le destinataire.
static const char *const kSenderName = "ANIWORLD";

#endif // MAILCONFIG_H
