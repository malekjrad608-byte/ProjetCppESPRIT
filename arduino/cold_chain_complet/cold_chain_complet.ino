// ============================================================================
//  ANIWORLD - Chaîne du froid des vaccins : carte RÉELLE (INPUT + OUTPUT sur un seul Arduino Uno)
//  Branchez l'Arduino en USB au PC, puis choisissez son port COM dans l'application (bouton "Frigo").
//  L'Arduino lit les capteurs et exécute les ordres ; c'est Qt qui décide (alerte si hors de 2-8 °C).
//
//  Envoie :  T:5.2   B:SIL   P:1 / P:0   E:CAPTEUR
//  Reçoit :  N (normal)   A (alerte)   S (silence)   L:texte (ignoré sans écran LCD)
//  Branchements : DS18B20 sur D2 (+4,7 kOhm vers 5V) | bouton D4 vers GND | interrupteur porte D5 vers GND
//                 LED verte D8 | LED rouge D9 (chacune avec 220 Ohm) | buzzer D10
// ============================================================================
#include <OneWire.h>
#include <DallasTemperature.h>

const int PIN_TEMP = 2, PIN_BTN_SILENCE = 4, PIN_PORTE = 5;
const int LED_VERTE = 8, LED_ROUGE = 9, BUZZER = 10;

OneWire oneWire(PIN_TEMP);
DallasTemperature capteur(&oneWire);

unsigned long dernierEnvoi = 0;
int ancienSilence = HIGH;
int anciennePorte = -1;
bool alarme = false, silence = false;

void modeNormal() { alarme = false; silence = false; digitalWrite(LED_VERTE, HIGH); digitalWrite(LED_ROUGE, LOW); noTone(BUZZER); }
void modeAlarme() { alarme = true;  digitalWrite(LED_VERTE, LOW);  digitalWrite(LED_ROUGE, HIGH); }

void setup()
{
    Serial.begin(9600);
    capteur.begin();
    pinMode(PIN_BTN_SILENCE, INPUT_PULLUP);
    pinMode(PIN_PORTE, INPUT_PULLUP);
    pinMode(LED_VERTE, OUTPUT);
    pinMode(LED_ROUGE, OUTPUT);
    pinMode(BUZZER, OUTPUT);
    modeNormal();
}

void loop()
{
    // INPUT : température toutes les 2 s
    if (millis() - dernierEnvoi >= 2000) {
        dernierEnvoi = millis();
        capteur.requestTemperatures();
        float t = capteur.getTempCByIndex(0);
        if (t == DEVICE_DISCONNECTED_C) Serial.println("E:CAPTEUR");
        else { Serial.print("T:"); Serial.println(t, 1); }
    }
    // INPUT : bouton silence (une fois par appui) et porte (quand elle change)
    int s = digitalRead(PIN_BTN_SILENCE);
    if (s == LOW && ancienSilence == HIGH) { Serial.println("B:SIL"); delay(50); }
    ancienSilence = s;
    int p = digitalRead(PIN_PORTE);
    if (p != anciennePorte) { anciennePorte = p; Serial.print("P:"); Serial.println(p == HIGH ? 1 : 0); }

    // OUTPUT : ordres de Qt
    if (Serial.available() > 0) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        if (cmd == "N") modeNormal();
        else if (cmd == "A") modeAlarme();
        else if (cmd == "S") { silence = true; noTone(BUZZER); }
    }
    if (alarme && !silence) {
        if ((millis() / 500) % 2 == 0) tone(BUZZER, 1000); else noTone(BUZZER);
    }
}
