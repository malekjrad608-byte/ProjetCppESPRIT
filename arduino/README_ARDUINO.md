# Chaîne du froid des vaccins — Arduino

Les fichiers de ce dossier n'ont PAS été testés par Claude (pas de Wokwi ni de carte disponibles) :
à vérifier dans Wokwi avant la séance. Les `diagram.json` sont une base : si une pièce ne se branche pas,
déplacez le fil dans l'éditeur graphique de Wokwi.

| Dossier | Rôle |
|---|---|
| `input_sketch/` | INPUT : lit capteur de température DS18B20, bouton silence, interrupteur porte, envoie `T:`, `B:SIL`, `P:` |
| `output_sketch/` | OUTPUT : reçoit `N`, `A`, `S`, `L:` de Qt ; LED verte/rouge, buzzer, écran LCD I2C |
| `cold_chain_complet/` | Les deux sur UNE seule carte réelle (sans LCD), à brancher en USB sur le PC |

## Wokwi (INPUT)
1. wokwi.com → compte → **New Project → Arduino Uno**.
2. Remplacer `sketch.ino` par `input_sketch/input_sketch.ino`.
3. Onglet `diagram.json` : tout remplacer par `input_sketch/diagram.json`.
4. Bouton **+ → New file** nommé `libraries.txt` : `OneWire` et `DallasTemperature`.
5. ▶ Play, ouvrir le Serial Monitor. Cliquer sur le capteur : changer la température → `T:5.0`, `T:12.3`...
   Bouton rouge → `B:SIL`. Interrupteur → `P:1` (ouverte) / `P:0` (fermée). **Save**.

## Wokwi (OUTPUT)
Mêmes étapes avec `output_sketch/`, `libraries.txt` = `LiquidCrystal I2C`.
Dans le Serial Monitor, taper : `A` (LED rouge + buzzer + « !! ALERTE FROID »), `S` (buzzer coupé), `N` (retour normal),
`L:Frigo 5.2C` (texte sur la 2e ligne).

## Pourquoi l'Arduino ne décide pas
L'Arduino mesure et exécute. La **règle métier** (hors de 2-8 °C = danger, message dans Rappels, alerte dans la Veille,
enregistrement Oracle) est dans l'application Qt (`coldchain.cpp`).

```
INPUT --T:9.5--> Qt : 9.5 > 8 ? oui --A--> OUTPUT (LED rouge + buzzer + LCD)
```

## Explication du code (questions possibles du prof)
- `pinMode(pin, INPUT_PULLUP)` : résistance interne reliée à 5 V ; bouton relâché = HIGH, appuyé (relié à GND) = LOW.
- `digitalRead` : lit l'état d'une broche (HIGH/LOW).
- `Serial.println` : envoie une ligne de texte au PC ; `Serial.readStringUntil('\n')` lit un ordre.
- `millis()` : temps écoulé depuis le démarrage ; permet d'envoyer toutes les 2 s sans bloquer (contrairement à `delay`).
- `tone(pin, 1000)` / `noTone` : buzzer à 1000 Hz ; `(millis()/500)%2` fait bip 0,5 s / silence 0,5 s.
- `delay(50)` : anti-rebond du bouton (évite de compter deux appuis).
