# ANIWORLD : application intégrée

Une seule application Qt/C++ pour cinq modules : Services, Stock, Employés, Locaux, Dossiers médicaux.

## Lancer
1. Qt Creator : ouvrir `ANIWORLD.pro`, kit Qt 6.7.3 MinGW 64 bits.
   Composants Qt requis : Serial Port, SVG, Network, Print Support, SQL (ODBC).
   Recommandé : Qt PDF (lecture des factures dans Stock).
2. Source ODBC 64 bits `Source_Projet2A18` vers Oracle. Pour d'autres identifiants :
   variables `ANIWORLD_ORACLE_DSN`, `ANIWORLD_ORACLE_USER`, `ANIWORLD_ORACLE_PASSWORD`.
3. Build > Exécuter qmake, puis Exécuter.

## Comptes
Au premier lancement, l'application crée `%LOCALAPPDATA%/ANIWORLD/ANIWORLD/comptes-aniworld.json` avec :
`admin`, `services`, `stock`, `employes`, `locaux`, `medical` (mot de passe = nom + `123`).
L'ancien fichier `accounts-local.json` de gestion_service n'est ni lu ni modifié. Si le fichier existe déjà (version sans Stock), le compte `stock` / `stock123` y est ajouté ; les autres comptes ne changent pas.
`admin` voit tout, les autres voient leur module.

## Organisation
| Dossier | Contenu |
|---|---|
| `src/mainwindow.*`, `src/appcontroller.*`, `src/login`, `src/auth` | fenêtre commune, navigation, connexion |
| `src/database/connection.*` | connexion Oracle unique (Singleton) |
| `src/models`, `src/widgets`, `src/dialogs`, `src/ui` | module Services |
| `src/modules/stock` | module Stock (`StockWidget`), voir `docs/stock/README.md` |
| `src/modules/employes` | module Employés (`PageEmployes`) |
| `src/modules/locaux` | module Locaux (`PageLocaux`, accueillie par `ModuleLocaux`) |
| `src/modules/dossiers` | module Dossiers médicaux (`PageDossiers`) |
| `arduino/` | les croquis des montages |

## Liens entre les modules
- Dossiers -> Services : le propriétaire d'un service est choisi dans MEDICAL.
- Services -> Employés et Locaux : le service (ID_SERV) est choisi dans SERVICE.
- Employés -> Services : responsable et planning viennent d'EMPLOYER.
- Employés -> Dossiers : l'employé du dossier vient d'EMPLOYER.
- Stock -> Locaux, Services et Employés : local de l'article, service du local et contact pour les alertes.
- Dossiers -> Stock : les traitements disponibles viennent de STOCK.
- Chaque page relit Oracle quand on l'ouvre.

## Classes renommées (même nom dans plusieurs projets)
| Avant | Maintenant |
|---|---|
| `Connection` (x5) | une seule, `src/database/connection.*` |
| `Arduino` (Employés / Locaux / Services) | `ArduinoRfid` / `ArduinoLcd` / `ArduinoBalance` |
| `Arduino` (Stock) | `ArduinoBalance`, utilisée par `AppelService` |
| `StatsCurveWidget` (Stock) | `StockStatsCurve` |
| `MainWindow` (Employés / Dossiers) | `PageEmployes` / `PageDossiers` |

## Arduino
Un port série ne s'ouvre qu'une fois : le RFID utilise le port seulement quand la page Employés est affichée,
et les boutons d'appel de service quand la page Stock est affichée.
Fermer la fenêtre Balance ou Écran LCD (et le Moniteur Série) avant de passer à un autre montage.

### Température des salles (Locaux) : capteur + LCD + LED
1. Arduino IDE : installer « DHT sensor library », « Adafruit Unified Sensor » et « LiquidCrystal I2C ».
2. Téléverser `arduino/locaux_temperature/temperature_salles/temperature_salles.ino` (remplace l'ancien `stock_temperature.ino`, gardé pour référence).
   À faire une seule fois : le programme reste dans la carte.
3. Brancher la carte, lancer l'application, ouvrir Locaux et cliquer sur une salle. La connexion est automatique.

| Composant | Broche |
|---|---|
| DHT11 OUT | D2 |
| LED jaune (normal), avec résistance 220 à 330 ohms en série | D8 |
| LED rouge (alerte), avec résistance 220 à 330 ohms en série | D9 |
| LCD I2C SDA / SCL | A4 / A5 |

La mesure est enregistrée dans LOCAL.TEMPERATURE pour la salle sélectionnée. Intervalle par défaut selon le type
(`Local::intervalleParDefaut`) ; pour le régler salle par salle : `sql/locaux/ajout_intervalle_temperature.sql`.

## GitHub (push, jamais « upload »)
```bash
git clone <URL du dépôt>
cd <dépôt>
git checkout -b integration
# copier ici le contenu de ce dossier (garder le dossier .git)
git add -A
git commit -m "Intégration des modules Services, Stock, Employés, Locaux et Dossiers médicaux"
git push -u origin integration
```
Ensuite chaque membre : `git fetch`, `git checkout integration`, `git pull`, modification dans son module, `git commit`, `git push`.
Quand tout est validé : `git checkout master`, `git merge integration`, `git push`.
