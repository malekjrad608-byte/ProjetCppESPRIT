ANIWORLD — Composeur Gmail intégré
==================================

- Expéditeur fixe : ANIMWORLD <ANIMWORLD@gmail.com>.
- Composeur intégré : À, Cc, Cci, Objet, rédaction enrichie et pièces jointes.
- Suggestions de destinataires issues des adresses COURRIEL des employés dans Oracle.
- Envoi via l'API Gmail officielle avec OAuth 2.0 (aucun mot de passe SMTP).
- Au premier envoi seulement, Google demande au propriétaire du compte de
  confirmer l'accès dans le navigateur système. Ensuite, les jetons sont
  renouvelés automatiquement et Envoyer transmet directement le message.
- Le jeton de renouvellement est sauvegardé dans Windows Credential Manager.
- L'application vérifie que le compte Google autorisé est bien ANIMWORLD@gmail.com.

PRÉPARATION OBLIGATOIRE
-----------------------
Créer un client OAuth « Desktop app » dans Google Cloud, activer Gmail API,
configurer l'écran de consentement et copier le fichier client téléchargé dans
le dossier de ANIWORLD2.exe sous le nom google_oauth_client.json.
Lire CONFIGURATION_GOOGLE_OAUTH.txt pour les étapes détaillées.

OUVRIR LE PROJET
----------------
Ouvrir ANIWORLD2.pro dans Qt Creator et reconstruire le projet.
Le projet utilise Qt Network pour HTTPS vers Google et Windows Credential
Manager pour stocker le jeton de renouvellement.

NOUVEAUTES (v2)
---------------
- Si google_oauth_client.json est introuvable, l'application cherche aussi dans le dossier
  courant, les 3 dossiers parents, AppData, et accepte le nom d'origine client_secret*.json.
- Sinon, une fenetre propose de selectionner le fichier JSON telecharge ; il est copie
  automatiquement dans AppData (plus besoin de le renommer ni de le deplacer).
- Le composeur propose de corriger les fautes de frappe courantes (ex. gamil.com -> gmail.com).
