// =====================================================================
//  ANIWORLD - Salle de stock : affichage de la temperature
//  Partie OUTPUT (Emna) - sens unique  BASE -> Qt -> ARDUINO
//
//  Toutes les 5 s, Qt lit la temperature dans la base Oracle, la compare
//  a l'intervalle 2-8 degres, puis envoie :
//        L:<nom>;<temperature>;<OK|ALERTE|VIDE>      ex : L:salle de stock 1;5.0;OK
//
//  L'Arduino l'affiche :
//    - ecran LCD 16x2 I2C (SDA=A4, SCL=A5)
//    - LED verte (D8) si OK, LED rouge (D9) si ALERTE
//  La comparaison est faite par Qt : l'Arduino ne fait qu'afficher.
// =====================================================================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const int LED_VERTE = 8;
const int LED_ROUGE = 9;
LiquidCrystal_I2C lcd(0x27, 16, 2);   // si l'ecran reste vide : essaie 0x3F

const unsigned long QT_MUET_MS = 12000;   // plus de message depuis 12 s = Qt deconnecte
unsigned long dernierMessageQt = 0;       // 0 = Qt n'a encore rien envoye
bool attenteAffichee = false;
String ligne = "";

// Ecrit une ligne de 16 caracteres sur le LCD (n = 0 en haut, 1 en bas)
void ecrireLigne(int n, String texte)
{
    while (texte.length() < 16) texte += " ";
    lcd.setCursor(0, n);
    lcd.print(texte.substring(0, 16));
}

void leds(bool verte, bool rouge)
{
    digitalWrite(LED_VERTE, verte ? HIGH : LOW);
    digitalWrite(LED_ROUGE, rouge ? HIGH : LOW);
}

void afficherAttente()
{
    leds(false, false);
    ecrireLigne(0, "ANIWORLD Stock");
    ecrireLigne(1, "Attente Qt...");
    attenteAffichee = true;
}

// Message recu de Qt :  L:<nom>;<temperature>;<etat>
void traiter(String msg)
{
    msg.trim();
    int pv1 = msg.indexOf(';');
    int pv2 = msg.indexOf(';', pv1 + 1);
    if (!msg.startsWith("L:") || pv1 < 0 || pv2 < 0)
        return;                                 // message incomplet : on l'ignore

    String nom  = msg.substring(2, pv1);        // ligne 1 du LCD
    String temp = msg.substring(pv1 + 1, pv2);  // ex : 5.0
    String etat = msg.substring(pv2 + 1);       // OK, ALERTE ou VIDE

    ecrireLigne(0, nom);
    if (etat == "VIDE") {                       // pas encore de mesure dans la base
        ecrireLigne(1, "Pas de mesure");
        leds(false, false);
    } else {
        bool ok = (etat == "OK");
        // (char)223 = symbole degre sur le LCD
        ecrireLigne(1, temp + String((char)223) + "C " + (ok ? "NORMAL" : "ALERTE"));
        leds(ok, !ok);                          // verte si OK, rouge si ALERTE
    }
    dernierMessageQt = millis();
    attenteAffichee = false;
}

void setup()
{
    Serial.begin(9600);                         // meme vitesse que dans Qt
    pinMode(LED_VERTE, OUTPUT);
    pinMode(LED_ROUGE, OUTPUT);
    lcd.init();
    lcd.backlight();
    afficherAttente();
}

void loop()
{
    // lecture des caracteres envoyes par Qt, jusqu'au retour a la ligne
    while (Serial.available() > 0) {
        char c = Serial.read();
        if (c == '\n') { traiter(ligne); ligne = ""; }
        else if (c != '\r' && ligne.length() < 60) ligne += c;
    }

    // Qt deconnecte (plus de message depuis 12 s) : on l'indique sur l'ecran
    if (!attenteAffichee && dernierMessageQt != 0 && millis() - dernierMessageQt > QT_MUET_MS)
        afficherAttente();
}
