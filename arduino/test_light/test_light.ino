const int PIN_LDR = A0;

void setup() {
  Serial.begin(9600);
}

void loop() {
  int raw = analogRead(PIN_LDR);
  Serial.println(raw);
  delay(500);
}