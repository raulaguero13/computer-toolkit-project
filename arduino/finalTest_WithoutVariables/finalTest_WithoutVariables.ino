#include <LiquidCrystal.h>

LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

const int LEDS[3] = {6, 8, 7};
const int PIN_BUZZER = 9;
const int PIN_Y = A2;
const int PIN_SW = A3;

const int LEFT_THRESHOLD = 800;
const int RIGHT_THRESHOLD = 200;
const unsigned long SAVE_LIMIT_MS = 400;
const unsigned long TIMEOUT_MS = 3000;

const char* NAMES[3] = {"LEFT", "CENTER", "RIGHT"};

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

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  for (int i = 0; i < 3; i++) pinMode(LEDS[i], OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_SW, INPUT_PULLUP);
  randomSeed(analogRead(A5));
  lcd.print("Penalty Trainer");
  lcd.setCursor(0, 1);
  lcd.print("You are the GK");
  delay(1500);
}

void loop() {
  while (readDirection() != -1) {}

  lcd.clear();
  lcd.print("Get ready...");
  delay(random(1000, 3001));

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

  bool saved = (answer == target) && (reactionTime <= SAVE_LIMIT_MS);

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
  Serial.print(",result=");
  Serial.println(saved ? "SAVE" : "GOAL");

  delay(1500);
}