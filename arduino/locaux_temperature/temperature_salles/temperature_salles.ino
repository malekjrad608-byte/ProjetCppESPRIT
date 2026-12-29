// =====================================================================
//  ANIWORLD - Température des salles : capteur DHT11 + LCD + 2 LED
//  Un seul programme pour toute la maquette (remplace les deux anciens).
//
//  Arduino -> Qt, toutes les 4 s :  T:23.0      (ou E:CAPTEUR si pas de réponse)
//  Qt enregistre la mesure dans LOCAL.TEMPERATURE pour la salle sélectionnée,
//  la compare à l'intervalle de CETTE salle, puis répond :
//  Qt -> Arduino :  L:<nom>;<temperature>;<OK|FROID|CHAUD|VIDE|CAPTEUR|CHOIX>
//
//  Câblage : DHT11 OUT -> D2    LED jaune (normal) -> D8    LED rouge (alerte) -> D9
//            LCD I2C  SDA -> A4, SCL -> A5    VCC -> 5V, GND -> GND
//
//  Bibliothèques : "DHT sensor library" + "Adafruit Unified Sensor" (Adafruit)
//                  "LiquidCrystal I2C" (Frank de Brabander)
// =====================================================================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

const int PIN_TEMP  = 2;
const int LED_OK    = 8;                  // jaune : température normale
const int LED_ROUGE = 9;                  // rouge : trop froid ou trop chaud (clignote)
#define TYPE_CAPTEUR DHT11

DHT capteur(PIN_TEMP, TYPE_CAPTEUR);
LiquidCrystal_I2C lcd(0x27, 16, 2);       // si l'écran reste vide : essaie 0x3F

const unsigned long PERIODE_MESURE_MS = 4000;
const unsigned long QT_MUET_MS = 12000;   // plus de message depuis 12 s = Qt déconnecté

unsigned long derniereMesure = 0;
unsigned long dernierMessageQt = 0;
unsigned long dernierCaractere = 0;
bool attenteAffichee = false;
bool alerte = false;
byte echecs = 0;                          // lectures ratées de suite
bool battement = false;                   // petite étoile qui change à chaque message reçu
char ligne[64];                           // message de Qt en cours de réception
byte longueur = 0;

// Écrit une ligne de 16 caractères sur le LCD (n = 0 en haut, 1 en bas)
void ecrireLigne(int n, String texte)
{
    while (texte.length() < 16) texte += ' ';
    lcd.setCursor(0, n);
    lcd.print(texte.substring(0, 16));
}

void afficherAttente()
{
    alerte = false;
    digitalWrite(LED_OK, LOW);
    digitalWrite(LED_ROUGE, LOW);
    ecrireLigne(0, "ANIWORLD Locaux");
    ecrireLigne(1, "Attente Qt...");
    attenteAffichee = true;
}

// Message reçu de Qt :  L:<nom>;<temperature>;<etat>
void traiter(String msg)
{
    msg.trim();
    int pv1 = msg.indexOf(';');
    int pv2 = msg.indexOf(';', pv1 + 1);
    if (!msg.startsWith("L:") || pv1 < 0 || pv2 < 0)
        return;                                   // message incomplet : on l'ignore

    String nom  = msg.substring(2, pv1);
    String temp = msg.substring(pv1 + 1, pv2) + String((char)223) + "C ";   // 223 = symbole degré
    String etat = msg.substring(pv2 + 1);

    ecrireLigne(0, nom);
    if (etat == "OK")           ecrireLigne(1, temp + "NORMAL");
    else if (etat == "FROID")   ecrireLigne(1, temp + "FROID !");
    else if (etat == "CHAUD")   ecrireLigne(1, temp + "CHAUD !");
    else if (etat == "CAPTEUR") ecrireLigne(1, "Erreur capteur");
    else if (etat == "CHOIX")   ecrireLigne(1, "Choisir salle");
    else                        ecrireLigne(1, "Pas de mesure");

    battement = !battement;                       // montre que la valeur vient d'être renouvelée
    lcd.setCursor(15, 1);
    lcd.print(battement ? "*" : " ");

    digitalWrite(LED_OK, etat == "OK" ? HIGH : LOW);
    alerte = (etat == "FROID" || etat == "CHAUD");
    if (!alerte)
        digitalWrite(LED_ROUGE, LOW);
    dernierMessageQt = millis();
    attenteAffichee = false;
}

void mesurer()
{
    float t = capteur.readTemperature();          // en °C
    if (isnan(t)) {
        // un DHT11 rate parfois une lecture : on réessaie après 2,1 s avant de signaler l'erreur
        if (echecs >= 1)
            Serial.println("E:CAPTEUR");
        else {
            echecs = 1;
            derniereMesure -= PERIODE_MESURE_MS - 2100;
        }
    } else {
        echecs = 0;
        Serial.print("T:");
        Serial.println(t, 1);                     // ex. T:23.0
    }
}

void setup()
{
    Serial.begin(9600);                           // même vitesse que dans Qt
    pinMode(LED_OK, OUTPUT);
    pinMode(LED_ROUGE, OUTPUT);
    lcd.init();
    lcd.backlight();
    capteur.begin();
    afficherAttente();
}

void loop()
{
    // 1. messages de Qt, jusqu'au retour à la ligne (jamais de delay() : rien n'est perdu)
    while (Serial.available() > 0) {
        char c = Serial.read();
        dernierCaractere = millis();
        if (c == '\n') {
            ligne[longueur] = '\0';
            traiter(String(ligne));
            longueur = 0;
        } else if (c != '\r' && longueur < sizeof(ligne) - 1) {
            ligne[longueur++] = c;
        }
    }

    // 2. mesure toutes les 4 s, jamais pendant la réception d'un message
    if (millis() - derniereMesure >= PERIODE_MESURE_MS && millis() - dernierCaractere > 50) {
        derniereMesure = millis();
        mesurer();
    }

    // 3. LED rouge clignotante en alerte
    if (alerte)
        digitalWrite(LED_ROUGE, (millis() / 400) % 2 ? HIGH : LOW);

    // 4. Qt déconnecté : on l'indique sur l'écran
    if (!attenteAffichee && millis() - dernierMessageQt > QT_MUET_MS)
        afficherAttente();
}
