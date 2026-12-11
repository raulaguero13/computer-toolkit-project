/*
 * Penalty Reaction Trainer
 * You are the goalkeeper: an LED shows where the penalty goes and you
 * must move the joystick to that side before the time limit runs out.
 * The limit depends on room light and temperature.
 *
 * Inputs : joystick (A1/A2/A3), LDR (A0), DHT11 (D13)
 * Outputs: 3 LEDs (D6/D8/D7), buzzer (D9), 16x2 LCD
 * Serial : sends JSON lines to Node-RED, receives text commands.
 */

#include <LiquidCrystal.h>
#include <DHT.h>

// ---------- Pins ----------
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);   // RS, E, D4, D5, D6, D7
DHT dht(13, DHT11);

const int LEDS[3] = {6, 8, 7};           // index 0 = LEFT, 1 = CENTER, 2 = RIGHT
const int PIN_BUZZER = 9;
const int PIN_Y = A2;                    // left/right axis of the joystick
const int PIN_SW = A3;                   // joystick button
const int PIN_LDR = A0;

// ---------- Fixed constants ----------
const int LEFT_THRESHOLD = 800;          // Y above this = joystick LEFT
const int RIGHT_THRESHOLD = 200;         // Y below this = joystick RIGHT
const unsigned long TIMEOUT_MS = 3000;   // no answer after this = too slow
const unsigned long SENSOR_INTERVAL_MS = 2000;  // DHT11 needs >= 2 s between reads
const int LDR_BRIGHT = 700;              // raw LDR value considered bright
const int LDR_DARK = 200;                // raw LDR value considered dark
const float MAX_TEMP_BONUS_MS = 50.0;
const float MAX_LIGHT_BONUS_MS = 60.0;

const char* NAMES[3] = {"LEFT", "CENTER", "RIGHT"};

// ---------- Settings changeable from the dashboard ----------
unsigned long baseLimitMs = 400;         // base time allowed to make a save
float msPerDegree = 5.0;                 // extra ms per degree above comfort
float comfortTempC = 22.0;
bool soundEnabled = true;

// ---------- Game state ----------
enum State { IDLE, COUNTDOWN, GO };
State state = IDLE;
unsigned long stateStart = 0;
unsigned long countdownMs = 0;
unsigned long goStart = 0;
unsigned long currentLimit = 0;
int target = 0;
bool startRequested = false;             // set by the START serial command

// ---------- Sensor data ----------
float lastTemp = 22.0;
float lastHum = 0.0;
unsigned long lastSensorTime = 0;

char lastResult[17] = "Penalty Trainer"; // text shown on LCD line 1 while idle

// ---------- Input helpers ----------

// Returns 0 (left), 1 (center = button), 2 (right) or -1 (nothing).
int readDirection() {
  int y = analogRead(PIN_Y);
  if (y > LEFT_THRESHOLD) return 0;
  if (y < RIGHT_THRESHOLD) return 2;
  if (digitalRead(PIN_SW) == LOW) return 1;
  return -1;
}

// True once, at the moment the joystick button is released.
bool buttonReleasedEdge() {
  static bool wasPressed = false;
  bool pressed = (digitalRead(PIN_SW) == LOW);
  bool edge = wasPressed && !pressed;
  wasPressed = pressed;
  return edge;
}

// ---------- Output helpers ----------

void turnOffLeds() {
  for (int i = 0; i < 3; i++) digitalWrite(LEDS[i], LOW);
}

void beep(int freq, int duration) {
  if (soundEnabled) tone(PIN_BUZZER, freq, duration);
  delay(duration + 20);
}

void playSaveSound() {
  beep(800, 100);
  beep(1200, 100);
  beep(1600, 200);
}

void playGoalSound() {
  beep(600, 200);
  beep(400, 200);
  beep(200, 500);
}

void showIdle() {
  lcd.clear();
  lcd.print(lastResult);
  lcd.setCursor(0, 1);
  lcd.print("Press to start");
}

// ---------- Game logic ----------

// Save limit = base + bonus for heat + bonus for low light.
unsigned long computeSaveLimit(float temp, int ldr) {
  float tempBonus = (temp - comfortTempC) * msPerDegree;
  tempBonus = constrain(tempBonus, 0.0, MAX_TEMP_BONUS_MS);

  int ldrClamped = constrain(ldr, LDR_DARK, LDR_BRIGHT);
  float lightBonus = (float)(LDR_BRIGHT - ldrClamped) /
                     (LDR_BRIGHT - LDR_DARK) * MAX_LIGHT_BONUS_MS;

  return baseLimitMs + (unsigned long)(tempBonus + lightBonus);
}

void beginRound() {
  currentLimit = computeSaveLimit(lastTemp, analogRead(PIN_LDR));
  countdownMs = random(1500, 3001);
  stateStart = millis();
  state = COUNTDOWN;

  lcd.clear();
  lcd.print("Get ready...");
  lcd.setCursor(0, 1);
  lcd.print("Limit: ");
  lcd.print(currentLimit);
  lcd.print("ms");
}

void sendRoundData(int answer, unsigned long reactionTime, bool saved) {
  Serial.print("{\"type\":\"round\",\"target\":\"");
  Serial.print(NAMES[target]);
  Serial.print("\",\"answer\":\"");
  Serial.print(answer == -1 ? "NONE" : NAMES[answer]);
  Serial.print("\",\"ms\":");
  Serial.print(reactionTime);
  Serial.print(",\"limit\":");
  Serial.print(currentLimit);
  Serial.print(",\"result\":\"");
  Serial.print(saved ? "SAVE" : "GOAL");
  Serial.println("\"}");
}

// Called once the player answered (or time ran out).
void finishRound(int answer, unsigned long reactionTime) {
  turnOffLeds();
  bool saved = (answer == target) && (reactionTime <= currentLimit);

  if (saved) {
    snprintf(lastResult, sizeof(lastResult), "SAVE! %lums", reactionTime);
  } else if (answer == -1) {
    snprintf(lastResult, sizeof(lastResult), "GOAL! Too slow");
  } else if (answer != target) {
    snprintf(lastResult, sizeof(lastResult), "GOAL! Wrong side");
  } else {
    snprintf(lastResult, sizeof(lastResult), "GOAL! %lums", reactionTime);
  }

  sendRoundData(answer, reactionTime, saved);

  lcd.clear();
  lcd.print(lastResult);
  if (saved) playSaveSound(); else playGoalSound();

  while (digitalRead(PIN_SW) == LOW) {}  // wait until the button is released
  buttonReleasedEdge();                  // consume that release so it does not start a round
  state = IDLE;
  showIdle();
}

// State machine step, called every loop().
void updateGame() {
  bool startPressed = buttonReleasedEdge();

  switch (state) {
    case IDLE:
      if (startPressed || startRequested) {
        startRequested = false;
        beginRound();
      }
      break;

    case COUNTDOWN:
      // Anti-cheat: moving the joystick early restarts the countdown.
      if (readDirection() != -1) stateStart = millis();
      if (millis() - stateStart >= countdownMs) {
        target = random(0, 3);
        digitalWrite(LEDS[target], HIGH);
        goStart = millis();
        state = GO;
      }
      break;

    case GO: {
      int answer = readDirection();
      if (answer != -1) {
        finishRound(answer, millis() - goStart);
      } else if (millis() - goStart >= TIMEOUT_MS) {
        finishRound(-1, 0);
      }
      break;
    }
  }
}

// ---------- Sensors and serial ----------

// Sends one sensor JSON line. Not done during GO so the timing stays exact.
void updateSensors() {
  if (state == GO) return;
  if (millis() - lastSensorTime < SENSOR_INTERVAL_MS) return;
  lastSensorTime = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) lastTemp = t;   // keep the last good value if a read fails
  if (!isnan(h)) lastHum = h;

  Serial.print("{\"type\":\"sensor\",\"temp\":");
  Serial.print(lastTemp, 1);
  Serial.print(",\"hum\":");
  Serial.print(lastHum, 1);
  Serial.print(",\"ldr\":");
  Serial.print(analogRead(PIN_LDR));
  Serial.println("}");
}

void sendAck(const char* cmd, float value) {
  Serial.print("{\"type\":\"ack\",\"cmd\":\"");
  Serial.print(cmd);
  Serial.print("\",\"value\":");
  Serial.print(value, 1);
  Serial.println("}");
}

// Handles one command line such as "LIMIT=350" or "START".
void handleCommand(char* line) {
  if (strcmp(line, "START") == 0) {
    startRequested = true;
    sendAck("START", 1);
    return;
  }

  char* equals = strchr(line, '=');
  if (equals == NULL) return;            // malformed: ignore
  *equals = '\0';
  float value = atof(equals + 1);

  if (strcmp(line, "LIMIT") == 0) {
    baseLimitMs = (unsigned long)constrain(value, 100, 1000);
    sendAck("LIMIT", baseLimitMs);
  } else if (strcmp(line, "TEMPSTEP") == 0) {
    msPerDegree = constrain(value, 0, 20);
    sendAck("TEMPSTEP", msPerDegree);
  } else if (strcmp(line, "COMFORT") == 0) {
    comfortTempC = constrain(value, 10, 35);
    sendAck("COMFORT", comfortTempC);
  } else if (strcmp(line, "SOUND") == 0) {
    soundEnabled = (value != 0);
    sendAck("SOUND", soundEnabled ? 1 : 0);
  }
}

// Collects characters until a newline, then handles the command.
void readSerialCommands() {
  static char buffer[32];
  static int length = 0;

  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (length > 0) {
        buffer[length] = '\0';
        handleCommand(buffer);
        length = 0;
      }
    } else if (length < (int)sizeof(buffer) - 1) {
      buffer[length++] = c;
    }
  }
}

// ---------- Arduino entry points ----------

void setup() {
  Serial.begin(9600);
  dht.begin();
  lcd.begin(16, 2);
  for (int i = 0; i < 3; i++) pinMode(LEDS[i], OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_SW, INPUT_PULLUP);
  randomSeed(analogRead(A5));
  showIdle();
}

void loop() {
  readSerialCommands();
  updateSensors();
  updateGame();
}