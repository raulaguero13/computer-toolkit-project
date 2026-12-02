const int PIN_IZQ = 6;
const int PIN_CEN = 7;
const int PIN_DER = 8;

const unsigned long CAMBIO_MS = 500;
unsigned long ultimoCambio = 0;
int ledActual = 0;

void apagarTodos() {
  digitalWrite(PIN_IZQ, LOW);
  digitalWrite(PIN_CEN, LOW);
  digitalWrite(PIN_DER, LOW);
}

void encenderLed(int numero) {
  apagarTodos();
  if (numero == 0) digitalWrite(PIN_IZQ, HIGH);
  if (numero == 1) digitalWrite(PIN_CEN, HIGH);
  if (numero == 2) digitalWrite(PIN_DER, HIGH);
}

void setup() {
  pinMode(PIN_IZQ, OUTPUT);
  pinMode(PIN_CEN, OUTPUT);
  pinMode(PIN_DER, OUTPUT);
}

void loop() {
  if (millis() - ultimoCambio >= CAMBIO_MS) {
    ultimoCambio = millis();
    encenderLed(ledActual);
    ledActual = (ledActual + 1) % 3;
  }
}
