// ============================================================================
//  ANIWORLD - Chaîne du froid des vaccins : partie OUTPUT (alarme)
//  Cet Arduino ne décide RIEN : il EXÉCUTE les ordres envoyés par l'application Qt.
//
//  Ordres reçus (9600 bauds, une ligne chacun) :
//     N              mode normal : LED verte, buzzer coupé, LCD "Frigo vaccins OK"
//     A              ALERTE : LED rouge, buzzer qui bipe, LCD "!! ALERTE FROID"
//     S              silence : le buzzer se tait, la LED rouge reste allumée
//     L:Frigo 5.2C   écrit le texte sur la 2e ligne du LCD
//  Bibliothèque : LiquidCrystal I2C
// ============================================================================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const int LED_VERTE  = 8;
const int LED_ROUGE  = 9;
const int BUZZER     = 10;

LiquidCrystal_I2C lcd(0x27, 16, 2);   // écran 16 colonnes x 2 lignes, adresse I2C 0x27 (A4=SDA, A5=SCL)

bool alarme = false;     // vrai tant que Qt a ordonné l'alerte
bool silence = false;    // vrai si le médecin a coupé le buzzer

// Efface une ligne du LCD puis y écrit le texte
void ecrireLigne(int ligne, const String &texte)
{
    lcd.setCursor(0, ligne);
    lcd.print("                ");     // 16 espaces : efface l'ancien texte
    lcd.setCursor(0, ligne);
    lcd.print(texte.substring(0, 16));
}

void modeNormal()
{
    alarme = false;
    silence = false;
    digitalWrite(LED_VERTE, HIGH);
    digitalWrite(LED_ROUGE, LOW);
    noTone(BUZZER);
    ecrireLigne(0, "Frigo vaccins OK");
}

void modeAlarme()
{
    alarme = true;
    digitalWrite(LED_VERTE, LOW);
    digitalWrite(LED_ROUGE, HIGH);
    ecrireLigne(0, "!! ALERTE FROID");
}

void setup()
{
    Serial.begin(9600);
    pinMode(LED_VERTE, OUTPUT);
    pinMode(LED_ROUGE, OUTPUT);
    pinMode(BUZZER, OUTPUT);
    lcd.init();
    lcd.backlight();
    modeNormal();
    ecrireLigne(1, "En attente de Qt");
}

void loop()
{
    // 1) Lire l'ordre envoyé par Qt (une ligne)
    if (Serial.available() > 0) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        if (cmd == "N")
            modeNormal();
        else if (cmd == "A")
            modeAlarme();
        else if (cmd == "S") {
            silence = true;
            noTone(BUZZER);
        } else if (cmd.startsWith("L:"))
            ecrireLigne(1, cmd.substring(2));
    }

    // 2) Buzzer : un bip d'une demi-seconde, puis une demi-seconde de silence (tant que l'alerte est active)
    if (alarme && !silence) {
        if ((millis() / 500) % 2 == 0)
            tone(BUZZER, 1000);
        else
            noTone(BUZZER);
    }
}
