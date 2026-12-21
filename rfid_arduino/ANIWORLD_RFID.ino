/*
 * ANIWORLD - RFID employee badge reader
 * Arduino UNO + MFRC522
 *
 * Serial protocol with Qt:
 *   Arduino -> Qt : UID:01020304\n
 *   Qt -> Arduino : OK\n      (employee found in Oracle)
 *   Qt -> Arduino : DENIED\n  (unknown / unassigned badge)
 *
 * IMPORTANT:
 * Arduino reads and transmits the UID only. It does NOT decide whether
 * the badge is authorized. Qt checks the local UID-to-ID_EMP mapping,
 * then performs a SELECT on Oracle.
 */

#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 10
#define RST_PIN 9

// Pins used by the original Wokwi project
const byte GREEN_LED_PIN = 7;
const byte RED_LED_PIN   = 6;
const byte BUZZER_PIN    = 5;

MFRC522 rfid(SS_PIN, RST_PIN);

void signalResult(bool accepted)
{
  const byte led = accepted ? GREEN_LED_PIN : RED_LED_PIN;
  const unsigned int frequency = accepted ? 1000 : 500;

  digitalWrite(led, HIGH);
  tone(BUZZER_PIN, frequency);
  delay(350);
  noTone(BUZZER_PIN);
  digitalWrite(led, LOW);
}

String readUid()
{
  String uid;

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) {
      uid += "0";
    }
    uid += String(rfid.uid.uidByte[i], HEX);
  }

  uid.toUpperCase();
  return uid;
}

void waitForQtResult()
{
  String result;
  const unsigned long startedAt = millis();

  // Wait at most 2 seconds for Qt's answer. No access decision is made here.
  while (millis() - startedAt < 2000) {
    while (Serial.available() > 0) {
      const char c = (char)Serial.read();

      if (c == '\n' || c == '\r') {
        result.trim();
        if (result == "OK") {
          signalResult(true);
          return;
        }
        if (result == "DENIED") {
          signalResult(false);
          return;
        }
        result = "";
      } else if (result.length() < 20) {
        result += c;
      }
    }
  }
}

void setup()
{
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();

  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);

  Serial.println("READY");
}

void loop()
{
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  const String uid = readUid();

  // One complete line is sent to Qt; Qt parses the UID and checks Oracle.
  Serial.print("UID:");
  Serial.println(uid);

  waitForQtResult();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  // Small debounce to avoid duplicate reads from the same presentation.
  delay(500);
}
