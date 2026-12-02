const int PIN_X = A1;
const int PIN_Y = A2;
const int PIN_SW = A3;

const unsigned long INTERVALO_MS = 200;
unsigned long ultimoEnvio = 0;

void setup() {
  Serial.begin(9600);
  pinMode(PIN_SW, INPUT_PULLUP);
}

void loop() {
  if (millis() - ultimoEnvio >= INTERVALO_MS) {
    ultimoEnvio = millis();
    int x = analogRead(PIN_X);
    int y = analogRead(PIN_Y);
    int pulsado = (digitalRead(PIN_SW) == LOW) ? 1 : 0;
    Serial.print("X=");
    Serial.print(x);
    Serial.print(" Y=");
    Serial.print(y);
    Serial.print(" SW=");
    Serial.println(pulsado);
  }
}