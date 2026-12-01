#include <DHT.h>

const int PIN_DHT = 13;
DHT dht(PIN_DHT, DHT11);

void setup() {
  Serial.begin(9600);
  dht.begin();
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (isnan(t) || isnan(h)) {
    Serial.println("Error leyendo DHT11");
  } else {
    Serial.print("Temp: ");
    Serial.print(t);
    Serial.print(" C  Hum: ");
    Serial.print(h);
    Serial.println(" %");
  }
  delay(500);
}