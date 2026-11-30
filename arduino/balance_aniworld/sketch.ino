#include <HX711.h>
#include <math.h>

HX711 balance;

const byte boutonTare = 4, boutonMesure = 5, ledStable = 6, buzzer = 7;
const float pointsParKg = 420.0;
long mesures[6];
byte compteur = 0, indexMesure = 0;
long poidsGrammes = 0;
bool stable = false, tarePressee = false, mesurePressee = false;
unsigned long dernierEchantillon = 0;

bool mesureValide() {
  return stable && poidsGrammes > 0 && poidsGrammes <= 5000;
}

void setup() {
  Serial.begin(9600);
  pinMode(boutonTare, INPUT_PULLUP);
  pinMode(boutonMesure, INPUT_PULLUP);
  pinMode(ledStable, OUTPUT);
  pinMode(buzzer, OUTPUT);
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
    Serial.print(F("WEIGHT_KG,"));
    Serial.print(poidsGrammes / 1000.0, 3);
    Serial.println(stable ? F(",STABLE") : F(",MOVING"));
  }
  const bool tare = digitalRead(boutonTare) == LOW;
  const bool mesure = digitalRead(boutonMesure) == LOW;
  const int commande = Serial.read(); // 'T' et 'M' proviennent de l'interface Qt.
  const bool capteurActif = compteur > 0 && millis() - dernierEchantillon < 1000;
  if (commande == 'T' || (tare && !tarePressee)) {
    if (balance.wait_ready_timeout(250)) {
      balance.tare(3);
      compteur = indexMesure = 0;
      stable = false;
      digitalWrite(ledStable, LOW);
      Serial.println(F("EVENT,TARE"));
      tone(buzzer, 1000, 80);
    } else {
      Serial.println(F("EVENT,NOT_READY"));
    }
  } else if (commande == 'M' || (mesure && !mesurePressee)) {
    if (capteurActif && mesureValide()) {
      Serial.print(F("MEASURE_KG,"));
      Serial.println(poidsGrammes / 1000.0, 3);
      tone(buzzer, 1800, 100);
    } else {
      Serial.println(F("EVENT,NOT_READY"));
    }
  }
  tarePressee = tare;
  mesurePressee = mesure;
  delay(5);
}
