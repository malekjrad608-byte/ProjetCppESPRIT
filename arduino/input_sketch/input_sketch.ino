// ============================================================================
//  ANIWORLD - Chaîne du froid des vaccins : partie INPUT (capteurs)
//  Cet Arduino LIT les capteurs et ENVOIE des messages texte au PC (application Qt).
//  Il ne décide RIEN : c'est l'application Qt qui compare la température à 2-8 °C.
//
//  Messages envoyés (9600 bauds, une ligne chacun) :
//     T:5.2    température du frigo en °C (toutes les 2 secondes)
//     B:SIL    bouton silence appuyé (une seule fois par appui)
//     P:1      porte du frigo ouverte        P:0 = porte fermée
//     E:CAPTEUR  capteur de température débranché
//  Bibliothèques : OneWire, DallasTemperature
// ============================================================================
#include <OneWire.h>
#include <DallasTemperature.h>

const int PIN_TEMP        = 2;   // capteur DS18B20 (fil DQ, résistance 4,7 kOhm vers 5V)
const int PIN_BTN_SILENCE = 4;   // bouton silence (l'autre côté sur GND)
const int PIN_PORTE       = 5;   // interrupteur de porte (l'autre côté sur GND)

OneWire oneWire(PIN_TEMP);
DallasTemperature capteur(&oneWire);

unsigned long dernierEnvoi = 0;  // moment du dernier envoi de température (millis)
int ancienSilence = HIGH;        // état précédent du bouton (pour détecter l'appui)
int anciennePorte = -1;          // état précédent de la porte (-1 = jamais lu)

void setup()
{
    Serial.begin(9600);                    // communication avec le PC (puis avec Qt)
    capteur.begin();                       // démarre le capteur
    pinMode(PIN_BTN_SILENCE, INPUT_PULLUP);  // bouton relâché = HIGH, appuyé = LOW
    pinMode(PIN_PORTE, INPUT_PULLUP);        // porte fermée (reliée à GND) = LOW, ouverte = HIGH
}

void loop()
{
    // 1) Température : toutes les 2 secondes
    if (millis() - dernierEnvoi >= 2000) {
        dernierEnvoi = millis();
        capteur.requestTemperatures();
        float t = capteur.getTempCByIndex(0);
        if (t == DEVICE_DISCONNECTED_C) {
            Serial.println("E:CAPTEUR");
        } else {
            Serial.print("T:");
            Serial.println(t, 1);          // 1 décimale : T:5.2
        }
    }

    // 2) Bouton silence : on envoie B:SIL une seule fois, au moment de l'appui
    int s = digitalRead(PIN_BTN_SILENCE);
    if (s == LOW && ancienSilence == HIGH) {
        Serial.println("B:SIL");
        delay(50);                         // anti-rebond : évite de compter l'appui deux fois
    }
    ancienSilence = s;

    // 3) Porte : on envoie seulement quand l'état change
    int p = digitalRead(PIN_PORTE);
    if (p != anciennePorte) {
        anciennePorte = p;
        Serial.print("P:");
        Serial.println(p == HIGH ? 1 : 0);
    }
}
