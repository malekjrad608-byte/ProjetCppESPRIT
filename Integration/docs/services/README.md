# ANIWORLD — Gestion Services uniquement

Copie indépendante extraite le 8 novembre 2026 du projet `C:/Users/malek/Documents/gestion_service`.

## Ouvrir

Dans Qt Creator, ouvrir `gestion_service.pro`, sélectionner le kit Qt 6.7.3 MinGW 64 bits, puis compiler/exécuter.
La copie contient la connexion, le login et le tableau de bord Services, le CRUD Services, les filtres/statistiques, le planning et la facture PDF.

La fenêtre propose uniquement Tableau de bord et Services. Aucun module de gestion Stock, Employés, Médical ou Locaux n'est inclus.

## Base de données

La connexion utilise le DSN Oracle du groupe. Le fichier `%LOCALAPPDATA%/ANIWORLD/ANIWORLD/oracle.ini` accepte les clés `dsn`, `username` et `passwordFile` dans la section `[oracle]`. Sous Windows, `passwordFile` désigne le fichier chiffré par DPAPI pour le compte Windows qui lance l’application. Les variables d’environnement `ANIWORLD_ORACLE_DSN`, `ANIWORLD_ORACLE_USER` et `ANIWORLD_ORACLE_PASSWORD` permettent aussi de configurer la connexion et sont prioritaires. La copie accepte les rôles Services et Admin.

Les modifications de Services portent donc sur la base commune existante. Les propriétaires déjà enregistrés sont lus dans MEDICAL pour le champ Propriétaire ; les employés sont lus pour le planning. Ces lectures indispensables restent dans des classes de modèle, sans copier les CRUD ou les interfaces des autres gestions. Une suppression reste soumise aux clés étrangères Oracle.

## Fichiers principaux

- `src/models/service.h/.cpp` : classe Service, attributs privés, getters/setters, CRUD.
- `src/widgets/servicewidget.h/.cpp` : affichage, boutons, signaux/slots.
- `src/dialogs/servicedialog.h/.cpp` : formulaire Ajouter/Modifier.
- `src/dialogs/serviceplanningdialog.h/.cpp` : planning des services.
- `src/models/invoicemodel.h/.cpp` et `src/ui/invoice.h/.cpp` : facture PDF.
- `src/models/servicereferences.h/.cpp` : lecture des propriétaires pour Services.
- `src/mainwindow.ui` : formulaire Designer Services uniquement.
- `src/mainwindow.h/.cpp` : fenêtre et navigation Services.
- `src/database/connection.h/.cpp` : connexion Oracle.

`build/` et `build_tests/` sont des dossiers générés ; les sources ne dépendent d'aucun fichier du projet original. Les tests de lecture, navigation, formulaire/annulation et export PDF sont dans `tests/service_only_tests.pro`.

La référence service se saisit sous la forme SRV- suivie de trois chiffres (ex. SRV-123), indépendamment du propriétaire. Elle est enregistrée dans SERVICE.REF_SERVICE ; le propriétaire dans SERVICE.PROPRIETAIRE. Les champs affichent une validation visuelle.

## Mise à jour du 20 novembre 2026

Courbes dynamiques (période, catégorie, mesure, actualisation automatique), planning hebdomadaire et liste détaillée. Les services non affectés restent visibles. Les tâches complémentaires des employés sont lues dans le même stockage local ANIWORLD que le projet intégré. Sur ce PC, les dix tâches Démo du 9 au 15 novembre sont donc visibles dans les deux versions. Aucun CRUD ni interface des quatre autres gestions n’est ajouté.

## Balance Arduino Uno

1. Extraire le ZIP de la branche gestion_service. Ouvrir gestion_service.pro dans Qt Creator avec Qt 6.7.3 MinGW 64 bits, Qt Serial Port, Qt SVG et Qt PDF. Exécuter qmake puis compiler. Les formulaires sont compilés par Qt. La connexion Oracle reste nécessaire pour ouvrir Services. Le contrôle du schéma accepte la table facultative FRIGO_TEMPERATURE.
2. Dans Arduino IDE, ouvrir arduino/Test_HX711_Plaque/Test_HX711_Plaque.ino et installer la bibliothèque HX711 de Bogdan Necula (bogde). Choisir Arduino Uno. Le dossier arduino/balance_aniworld contient les fichiers Wokwi correspondants. Le fichier diagram.json décrit le montage dans Wokwi.
3. Le HX711 utilise D2 pour DT et D3 pour SCK. Les boutons Tare (D4) et Envoi (D5) sont actifs à LOW. La LED de stabilité utilise D6. Ce programme fonctionne sans écran ni buzzer. Le facteur 420 du simulateur doit être étalonné avec une masse connue avant une pesée réelle.
4. Fermer le Moniteur série pour libérer le port. Dans Services, ouvrir Balance Arduino ou utiliser le badge USB. La détection d'une carte reconnue ouvre aussi la fenêtre. La liaison série fonctionne à 9600 bauds.
5. Qt fige la première lecture positive jusqu'à 5 kg, même si elle varie encore. Reset libère cette lecture pour la suivante. Le bouton physique Tare effectue la mise à zéro du capteur. Envoi ou le bouton D5 confirme la valeur affichée dans la fenêtre. La version Services seule ne modifie ni MEDICAL ni STOCK. Une lecture figée ne garantit pas la stabilité du poids.

Les tests dans tests/service_only_tests.pro couvrent la réception série simulée, la navigation, le formulaire, le planning, les courbes et la facture PDF. Le test scaleFrames peut être lancé seul sans Oracle.
