const byte pins[] = {4, 5};
bool stable[] = {HIGH, HIGH};
bool last[] = {HIGH, HIGH};
unsigned long changed[] = {0, 0};
void setup() {
  Serial.begin(9600);
  for (byte i=0; i<2; ++i) pinMode(pins[i], INPUT_PULLUP);
}
void loop() {
  for (byte i=0; i<2; ++i) {
    bool value = digitalRead(pins[i]);
    if (value != last[i]) { last[i]=value; changed[i]=millis(); }
    if (value != stable[i] && millis()-changed[i]>=30) {
      stable[i]=value;
      if (value==LOW) Serial.println(i==0 ? "NEXT" : "CONFIRM");
    }
  }
}
