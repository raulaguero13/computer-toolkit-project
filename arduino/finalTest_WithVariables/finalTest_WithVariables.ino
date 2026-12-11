#include <LiquidCrystal.h>
#include <DHT.h>

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);
DHT dht(13, DHT11);

const int LEDS[3] = {6, 8, 7};
const int PIN_BUZZER = 9;
const int PIN_Y = A2;
const int PIN_SW = A3;
const int PIN_LDR = A0;

const int LEFT_THRESHOLD = 800;
const int RIGHT_THRESHOLD = 200;
const unsigned long TIMEOUT_MS = 3000;

const unsigned long BASE_LIMIT_MS = 400;
const float COMFORT_TEMP_C = 22.0;
const float MS_PER_DEGREE = 5.0;
const float MAX_TEMP_BONUS_MS = 50.0;
const int LDR_BRIGHT = 700;
const int LDR_DARK = 200;
const float MAX_LIGHT_BONUS_MS = 60.0;

const char* NAMES[3] = {"LEFT", "CENTER", "RIGHT"};

float lastTemp = 22.0;

int readDirection() {
  int y = analogRead(PIN_Y);
  if (y > LEFT_THRESHOLD) return 0;
  if (y < RIGHT_THRESHOLD) return 2;
  if (digitalRead(PIN_SW) == LOW) return 1;
  return -1;
}

void turnOffLeds() {
  for (int i = 0; i < 3; i++) digitalWrite(LEDS[i], LOW);
}

void playSaveSound() {
  tone(PIN_BUZZER, 800, 100);
  delay(120);
  tone(PIN_BUZZER, 1200, 100);
  delay(120);
  tone(PIN_BUZZER, 1600, 200);
  delay(220);
}

void playGoalSound() {
  tone(PIN_BUZZER, 600, 200);
  delay(220);
  tone(PIN_BUZZER, 400, 200);
  delay(220);
  tone(PIN_BUZZER, 200, 500);
  delay(520);
}

unsigned long computeSaveLimit(float temp, int ldr) {
  float tempBonus = (temp - COMFORT_TEMP_C) * MS_PER_DEGREE;
  tempBonus = constrain(tempBonus, 0.0, MAX_TEMP_BONUS_MS);

  int ldrClamped = constrain(ldr, LDR_DARK, LDR_BRIGHT);
  float lightBonus = (float)(LDR_BRIGHT - ldrClamped) /
                     (LDR_BRIGHT - LDR_DARK) * MAX_LIGHT_BONUS_MS;

  return BASE_LIMIT_MS + (unsigned long)(tempBonus + lightBonus);
}

void setup() {
  Serial.begin(9600);
  dht.begin();
  lcd.begin(16, 2);
  for (int i = 0; i < 3; i++) pinMode(LEDS[i], OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_SW, INPUT_PULLUP);
  randomSeed(analogRead(A5));
  lcd.print("Penalty Trainer");
  lcd.setCursor(0, 1);
  lcd.print("You are the GK");
  delay(2000);
}

void loop() {
  while (readDirection() != -1) {}

  float t = dht.readTemperature();
  if (!isnan(t)) lastTemp = t;
  int ldr = analogRead(PIN_LDR);
  unsigned long saveLimit = computeSaveLimit(lastTemp, ldr);

  lcd.clear();
  lcd.print("Get ready...");
  lcd.setCursor(0, 1);
  lcd.print("Limit: ");
  lcd.print(saveLimit);
  lcd.print("ms");
  delay(random(1500, 3001));

  int target = random(0, 3);
  digitalWrite(LEDS[target], HIGH);
  unsigned long startTime = millis();

  int answer = -1;
  unsigned long reactionTime = 0;
  while (millis() - startTime < TIMEOUT_MS) {
    answer = readDirection();
    if (answer != -1) {
      reactionTime = millis() - startTime;
      break;
    }
  }
  turnOffLeds();

  bool saved = (answer == target) && (reactionTime <= saveLimit);

  lcd.clear();
  if (saved) {
    lcd.print("SAVE!");
    lcd.setCursor(0, 1);
    lcd.print("Time: ");
    lcd.print(reactionTime);
    lcd.print("ms");
    playSaveSound();
  } else {
    lcd.print("GOAL!");
    lcd.setCursor(0, 1);
    if (answer == -1) {
      lcd.print("Too slow");
    } else if (answer != target) {
      lcd.print("Wrong side");
    } else {
      lcd.print("Late: ");
      lcd.print(reactionTime);
      lcd.print("ms");
    }
    playGoalSound();
  }

  Serial.print("ROUND,target=");
  Serial.print(NAMES[target]);
  Serial.print(",answer=");
  Serial.print(answer == -1 ? "NONE" : NAMES[answer]);
  Serial.print(",ms=");
  Serial.print(reactionTime);
  Serial.print(",limit=");
  Serial.print(saveLimit);
  Serial.print(",temp=");
  Serial.print(lastTemp);
  Serial.print(",ldr=");
  Serial.print(ldr);
  Serial.print(",result=");
  Serial.println(saved ? "SAVE" : "GOAL");

  delay(1500);
}