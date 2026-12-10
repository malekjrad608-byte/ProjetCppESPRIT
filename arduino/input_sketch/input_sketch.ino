// ANIWORLD - Capteur DHT11 : envoie la température au PC (Qt) toutes les 4 secondes
// Format envoyé : T:23.0   (Qt l'enregistre dans MEDICAL.TEMPERATURE)
// Bibliothèque : "DHT sensor library" (Adafruit)
#include <DHT.h>

const int PIN_TEMP = 2;
#define TYPE_CAPTEUR DHT11
DHT capteur(PIN_TEMP, TYPE_CAPTEUR);

void setup()
{
    Serial.begin(9600);      // même vitesse que dans Qt
    capteur.begin();
}

void loop()
{
    float t = capteur.readTemperature();   // en °C
    if (isnan(t)) {
        Serial.println("E:CAPTEUR");       // capteur mal branché
    } else {
        Serial.print("T:");
        Serial.println(t, 1);              // ex. T:23.0
    }
    delay(4000);                           // toutes les 4 secondes
}
