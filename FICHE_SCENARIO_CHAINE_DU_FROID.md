# Fiche scénario Arduino — « Chaîne du froid des vaccins »
Module : Gestion des dossiers médicaux (ANIWORLD) — rattaché aux métiers *Rappels vaccinaux* et *Veille sanitaire*.

**Problème** : les vaccins doivent rester entre **2 et 8 °C**. Hors de cette plage, ils peuvent être abîmés et les rappels
vaccinaux ne sont plus fiables.

**INPUT (Arduino lit)** : capteur de température DS18B20 · bouton silence · interrupteur de porte du frigo.
Messages série (9600 bauds) : `T:5.2` · `B:SIL` · `P:1` (ouverte) / `P:0` (fermée).

**Décision (Qt, pas l'Arduino)** : l'application compare la température à 2-8 °C → état **Normal** ou **Danger**.

**OUTPUT (Arduino exécute)** : LED verte (normal) / LED rouge (danger) · buzzer (bip 0,5 s) · écran LCD 16x2
(« Frigo vaccins OK » / « !! ALERTE FROID » + « Frigo 5.2C »). Ordres reçus de Qt : `N` · `A` · `S` · `L:texte`.

**Alerte dans l'application** : bouton « 🧊 5,2 °C » (vert/rouge) sur la page Dossiers · fenêtre « Frigo vaccins »
(température, état, historique) · bandeau rouge dans **Rappels** et dans **Veille sanitaire** :
« Frigo hors plage : vérifiez les vaccins avant de les administrer ».

**Lien avec la base de données** : table `FRIGO_TEMPERATURE` (script `frigo_temperature.sql`, à valider par l'équipe) :
une mesure à chaque changement d'état puis au plus 1 par minute (15 s en danger). L'état « Danger » enregistré = alerte historisée.
Sans la table, les mesures restent en mémoire et l'application l'indique.

**Limites honnêtes** : aide à la décision (le vétérinaire vérifie les vaccins selon le fabricant) · mode simulation
disponible sans carte, toujours signalé « SIMULATION ».

**Démo** : Wokwi INPUT (changer la température → `T:` dans le Serial Monitor) · Wokwi OUTPUT (taper `A` → LED rouge + buzzer + LCD) ·
Qt (T:9.5 → Danger → ordre `A`). Voir `arduino/README_ARDUINO.md`.
