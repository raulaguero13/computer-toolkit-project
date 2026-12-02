const int PIN_Y = A2;
const int PIN_SW = A3;

const int UMBRAL_IZQ = 800;
const int UMBRAL_DER = 220;

const unsigned long INTERVALO_MS = 200;
unsigned long ultimoEnvio = 0;

int leerDireccion() {
  if (digitalRead(PIN_SW) == LOW) return 1;
  int y = analogRead(PIN_Y);
  if (y > UMBRAL_IZQ) return 0;
  if (y < UMBRAL_DER) return 2;
  return -1;
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_SW, INPUT_PULLUP);
}

void loop() {
  if (millis() - ultimoEnvio >= INTERVALO_MS) {
    ultimoEnvio = millis();
    int d = leerDireccion();
    if (d == 0) Serial.println("IZQUIERDA");
    else if (d == 1) Serial.println("CENTRO");
    else if (d == 2) Serial.println("DERECHA");
    else Serial.println("reposo");
  }
}