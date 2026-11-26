#include <HX711.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <math.h>

HX711 balance;
LiquidCrystal_I2C lcd(0x27, 16, 2);

const byte boutonTare = 4, boutonMesure = 5, ledStable = 6, buzzer = 7;
const float pointsParKg = 420.0;
long mesures[6];
byte compteur = 0, indexMesure = 0;
long poidsGrammes = 0, poidsAffiche = -999999;
bool stable = false, stableAffiche = false, tarePressee = false, mesurePressee = false;
unsigned long dernierEchantillon = 0, debutMessage = 0;
bool messageActif = false;

void effacerLigne(byte ligne) {
  lcd.setCursor(0, ligne);
  lcd.print(F("                "));
  lcd.setCursor(0, ligne);
}

void message(const __FlashStringHelper *texte) {
  effacerLigne(1);
  lcd.print(texte);
  debutMessage = millis();
  messageActif = true;
}

bool mesureValide() {
  return stable && poidsGrammes > 0 && poidsGrammes <= 5000;
}

void setup() {
  Serial.begin(115200);
  pinMode(boutonTare, INPUT_PULLUP);
  pinMode(boutonMesure, INPUT_PULLUP);
  pinMode(ledStable, OUTPUT);
  pinMode(buzzer, OUTPUT);
  lcd.init();
  lcd.backlight();
  lcd.print(F("ANIWORLD BALANCE"));
  balance.begin(2, 3);
  balance.set_scale(pointsParKg);
  balance.set_offset(0);
  Serial.println(F("ANIWORLD | Balance 5 kg"));
}

void loop() {
  if (millis() - dernierEchantillon >= 180 && balance.is_ready()) {
    dernierEchantillon = millis();
    poidsGrammes = lround(balance.get_units() * 1000.0);
    mesures[indexMesure] = poidsGrammes;
    indexMesure = (indexMesure + 1) % 6;
    if (compteur < 6) ++compteur;
    long bas = mesures[0], haut = mesures[0];
    for (byte i = 1; i < compteur; ++i) {
      bas = min(bas, mesures[i]);
      haut = max(haut, mesures[i]);
    }
    stable = compteur == 6 && haut - bas < 20;
    digitalWrite(ledStable, mesureValide());
    if (poidsAffiche != poidsGrammes || stableAffiche != stable ||
        (messageActif && millis() - debutMessage >= 1500)) {
      effacerLigne(0);
      lcd.print(F("Poids: "));
      lcd.print(poidsGrammes / 1000.0, 3);
      lcd.print(F(" kg"));
      if (!messageActif || millis() - debutMessage >= 1500) {
        messageActif = false;
        effacerLigne(1);
        if (poidsGrammes < 0) lcd.print(F("Refaire la tare"));
        else if (poidsGrammes == 0) lcd.print(F("Poser un objet"));
        else if (poidsGrammes > 5000) lcd.print(F("Hors capacite"));
        else lcd.print(stable ? F("STABLE: MESURER") : F("Stabilisation"));
      }
      if (poidsAffiche != poidsGrammes || stableAffiche != stable) {
        Serial.print(F("WEIGHT_KG,"));
        Serial.print(poidsGrammes / 1000.0, 3);
        Serial.println(stable ? F(",STABLE") : F(",MOVING"));
      }
      poidsAffiche = poidsGrammes;
      stableAffiche = stable;
    }
  }
  const bool tare = digitalRead(boutonTare) == LOW;
  const bool mesure = digitalRead(boutonMesure) == LOW;
  if (tare && !tarePressee) {
    balance.tare(3);
    compteur = indexMesure = 0;
    stable = false;
    digitalWrite(ledStable, LOW);
    message(F("Tare effectuee"));
    Serial.println(F("EVENT,TARE"));
    tone(buzzer, 1000, 80);
  } else if (mesure && !mesurePressee) {
    if (mesureValide()) {
      Serial.print(F("MEASURE_KG,"));
      Serial.println(poidsGrammes / 1000.0, 3);
      message(F("Mesure envoyee"));
      tone(buzzer, 1800, 100);
    } else {
      message(F("Attendre / poser"));
    }
  }
  tarePressee = tare;
  mesurePressee = mesure;
  delay(5);
}
