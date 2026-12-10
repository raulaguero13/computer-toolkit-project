const int PIN_BUZZER = 9;

void pitar(int frecuencia, int duracion) {
  tone(PIN_BUZZER, frecuencia, duracion);
  delay(duracion + 50);
}

void setup() {
  pitar(440, 200);
  pitar(660, 200);
  pitar(880, 400);
}

void loop() {
}
