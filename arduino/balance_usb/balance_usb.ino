// Arduino Uno seule : le poids est choisi dans Qt, en centiemes de kg.
char input[16];
byte used = 0;
bool overflow = false;
unsigned long lastReady = 0;

void setup() {
  Serial.begin(9600);
}

void loop() {
  if (millis() - lastReady >= 750) {
    Serial.println(F("READY,USB_WEIGHT"));
    lastReady = millis();
  }
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      input[used] = 0;
      char *end;
      if (!overflow && used > 2 && input[0] == 'W' && input[1] == ',') {
        long value = strtol(input + 2, &end, 10);
        if (*end == 0 && value > 0 && value <= 10000) {
          Serial.print(F("USB_KG,"));
          Serial.println(value / 100.0, 2);
        }
      }
      overflow = false;
      used = 0;
    } else if (used < sizeof(input) - 1) {
      input[used++] = c;
    } else {
      overflow = true;
    }
  }
}
