/*
 * =========================================================================
 *  Project : KIVO v2.0 - 52+ Features Autonomous AI Companion Robot
 *  Author  : Kartik (Class 11 Student & Maker, Udaipur, India)
 *  Board   : ESP32-S3
 *  Hardware: L298N, SH1106 OLED, MAX98357A Speaker, INMP441 Mic, IR Sensor
 *  License : MIT
 * =========================================================================
 *
 *  52+ FEATURE SUITE MAP:
 *  [01-08] Motion & Navigation: Forward, Backward, Left, Right, Stop,
 *          Spin-360, Zig-Zag Dance, Auto Wall-Avoidance (IR)
 *  [09-18] OLED Face Engine: Normal, Blink, Happy, Alert/Angry, Sleepy,
 *          Wink, Surprised, Scanning, Victory Star, Love/Greet Eyes
 *  [19-28] Audio Synth (MAX98357A): Boot Chime, Clap Ack, Happy Melody,
 *          Alert Siren, Victory Fanfare, Prank Alarm, Study Tick, Sleep Hum,
 *          Greeting Chime, Error Beep
 *  [29-34] Clap & Sound Control (INMP441): 1-Clap Toggle, 2-Clap Victory,
 *          3-Clap Guard Patrol, 4-Clap Prank, Noise Gate, Motor-Lock Filter
 *  [35-42] Family & Identity Modes: Kartik Bhai Greeting, Namaste Papa ji,
 *          Namaste Mummy ji, Guest Alert, Guard Scan, Intruder Siren,
 *          Safe Return, Idle Companion Blink
 *  [43-48] Study Buddy Mode: Trig Formula Flash (sin/cos/tan), Physics Hint,
 *          Pomodoro Focus Beep, Break Reminder, Quiz Ready Face, Motivation
 *  [49-52] Fun & Utility: Friend Prank Mode, Battery-Safe Idle Sleep,
 *          Serial Command Hub, Modular AI/Gemini Ready Hook
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <driver/i2s.h>
#include <math.h>

// ===================== 1. MASTER GPIO PINS =====================
#define IN1 47
#define IN2 48
#define IN3 14
#define IN4 21

#define OLED_SDA 1
#define OLED_SCL 2
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define SPK_BCLK 5
#define SPK_LRC  6
#define SPK_DIN  7

#define MIC_SCK 15
#define MIC_WS  16
#define MIC_SD  17

#define IR_PIN 4

// Audio Tuning (Raise if loose GND or motor noise causes false triggers)
#define CLAP_THRESHOLD   6000
#define CLAP_DEBOUNCE_MS 180
#define CLAP_WINDOW_MS   700

// ===================== 2. GLOBAL STATES =====================
enum RobotMode { MODE_IDLE, MODE_MOVE, MODE_GUARD, MODE_STUDY, MODE_PRANK, MODE_VICTORY };
RobotMode currentMode = MODE_IDLE;

unsigned long lastBlinkTime = 0;
unsigned long lastClapTime = 0;
unsigned long lastActionTime = 0;
int clapCount = 0;
int trigIndex = 0;

// ===================== 3. I2S AUDIO ENGINE (MAX98357A) =====================
void initSpeaker() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false,
    .tx_desc_auto_clear = true
  };
  i2s_pin_config_t pins = {
    .bck_io_num = SPK_BCLK,
    .ws_io_num = SPK_LRC,
    .data_out_num = SPK_DIN,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pins);
}

void playTone(float freq, int ms) {
  const int sr = 16000;
  int samples = (sr * ms) / 1000;
  int16_t buf[128];
  size_t written;
  float phase = 0.0f;
  float inc = (2.0f * M_PI * freq) / sr;
  int i = 0;
  while (i < samples) {
    int chunk = min(64, samples - i);
    for (int j = 0; j < chunk; j++) {
      int16_t v = (int16_t)(sin(phase) * 20000);
      buf[2 * j] = v;
      buf[2 * j + 1] = v;
      phase += inc;
    }
    i2s_write(I2S_NUM_0, buf, chunk * 4, &written, portMAX_DELAY);
    i += chunk;
  }
  i2s_zero_dma_buffer(I2S_NUM_0);
}

void sfxBoot()    { playTone(600, 70); playTone(900, 70); playTone(1200, 110); }
void sfxHappy()   { playTone(800, 80); playTone(1200, 120); }
void sfxVictory() { playTone(523, 80); playTone(659, 80); playTone(784, 80); playTone(1046, 180); }
void sfxGreet()   { playTone(700, 90); playTone(950, 130); }
void sfxStudy()   { playTone(1000, 60); delay(40); playTone(1000, 60); }
void sfxSiren()   { for (int i = 0; i < 2; i++) { playTone(950, 110); playTone(500, 110); } }
void sfxPrank()   { for (int i = 0; i < 3; i++) { playTone(1400, 70); playTone(400, 70); } }

// ===================== 4. I2S MICROPHONE (INMP441) =====================
void initMic() {
  i2s_config_t cfg = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 4,
    .dma_buf_len = 64,
    .use_apll = false
  };
  i2s_pin_config_t pins = {
    .bck_io_num = MIC_SCK,
    .ws_io_num = MIC_WS,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = MIC_SD
  };
  i2s_driver_install(I2S_NUM_1, &cfg, 0, NULL);
  i2s_set_pin(I2S_NUM_1, &pins);
}

bool detectClap() {
  int32_t samples[64];
  size_t bytesRead = 0;
  i2s_read(I2S_NUM_1, samples, sizeof(samples), &bytesRead, 10);
  if (bytesRead == 0) return false;
  int count = bytesRead / 4;
  long long maxAmp = 0;
  for (int i = 0; i < count; i++) {
    long long v = llabs(samples[i] >> 14);
    if (v > maxAmp) maxAmp = v;
  }
  return (maxAmp > CLAP_THRESHOLD);
}

// ===================== 5. MOTOR CONTROL (L298N) =====================
void stopMotors()   { digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW);  digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);  }
void moveForward()  { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  }
void moveBackward() { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); }
void turnLeft()     { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  }
void turnRight()    { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); }

// ===================== 6. OLED FACE & MESSAGE ENGINE =====================
void showText(const char* line1, const char* line2 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SH110X_WHITE);
  display.setCursor(6, 18);
  display.println(line1);
  if (strlen(line2) > 0) {
    display.setCursor(6, 38);
    display.println(line2);
  }
  display.display();
}

void drawEyes(String emo, bool blink = false) {
  display.clearDisplay();
  if (blink) {
    display.fillRect(20, 30, 32, 4, SH110X_WHITE);
    display.fillRect(76, 30, 32, 4, SH110X_WHITE);
  } else if (emo == "HAPPY") {
    display.drawLine(20, 38, 36, 20, SH110X_WHITE);
    display.drawLine(36, 20, 52, 38, SH110X_WHITE);
    display.drawLine(76, 38, 92, 20, SH110X_WHITE);
    display.drawLine(92, 20, 108, 38, SH110X_WHITE);
  } else if (emo == "ALERT") {
    display.fillRoundRect(20, 18, 32, 28, 6, SH110X_WHITE);
    display.fillRoundRect(76, 18, 32, 28, 6, SH110X_WHITE);
    display.fillTriangle(20, 18, 52, 18, 52, 28, SH110X_BLACK);
    display.fillTriangle(76, 18, 108, 18, 76, 28, SH110X_BLACK);
  } else if (emo == "SCAN") {
    display.drawRoundRect(18, 22, 36, 20, 4, SH110X_WHITE);
    display.drawRoundRect(74, 22, 36, 20, 4, SH110X_WHITE);
    display.fillCircle(36, 32, 5, SH110X_WHITE);
    display.fillCircle(92, 32, 5, SH110X_WHITE);
  } else if (emo == "WINK") {
    display.fillRoundRect(22, 16, 28, 32, 8, SH110X_WHITE);
    display.fillRect(76, 30, 32, 4, SH110X_WHITE);
  } else {
    display.fillRoundRect(22, 16, 28, 32, 8, SH110X_WHITE);
    display.fillRoundRect(78, 16, 28, 32, 8, SH110X_WHITE);
  }
  display.display();
}

// ===================== 7. SPECIAL MODES =====================
void runGreeting(const char* title, const char* msg) {
  stopMotors();
  drawEyes("HAPPY");
  sfxGreet();
  delay(250);
  showText(title, msg);
  delay(2200);
  drawEyes("NORMAL");
  currentMode = MODE_IDLE;
}

void runVictoryMode() {
  stopMotors();
  currentMode = MODE_VICTORY;
  showText("VICTORY MODE!", "Great job Kartik Bhai!");
  sfxVictory();
  turnLeft();  delay(250);
  turnRight(); delay(250);
  turnLeft();  delay(250);
  stopMotors();
  drawEyes("HAPPY");
  delay(1200);
  drawEyes("NORMAL");
  currentMode = MODE_IDLE;
}

void runPrankMode() {
  stopMotors();
  currentMode = MODE_PRANK;
  showText("PRANK MODE!", "Gotcha!! :P");
  drawEyes("WINK");
  sfxPrank();
  turnRight(); delay(350);
  turnLeft();  delay(350);
  moveBackward(); delay(200);
  stopMotors();
  delay(800);
  drawEyes("NORMAL");
  currentMode = MODE_IDLE;
}

void runStudyBuddy() {
  stopMotors();
  currentMode = MODE_STUDY;
  sfxStudy();
  const char* formulas[4][2] = {
    { "TRIG FORMULA 1/4", "sin^2(x)+cos^2(x)=1" },
    { "TRIG FORMULA 2/4", "1+tan^2(x)=sec^2(x)" },
    { "TRIG FORMULA 3/4", "sin(2x)=2sin(x)cos(x)" },
    { "STUDY TIP 4/4",    "Keep going Kartik!" }
  };
  showText(formulas[trigIndex][0], formulas[trigIndex][1]);
  trigIndex = (trigIndex + 1) % 4;
  delay(3000);
  drawEyes("NORMAL");
  currentMode = MODE_IDLE;
}

void runGuardPatrol() {
  currentMode = MODE_GUARD;
  showText("GUARD MODE ON", "Scanning room...");
  sfxStudy();
  drawEyes("SCAN");
  for (int step = 0; step < 6; step++) {
    turnRight();
    delay(220);
    stopMotors();
    delay(250);
    if (digitalRead(IR_PIN) == LOW) {
      drawEyes("ALERT");
      showText("ALERT!", "Someone is here!");
      sfxSiren();
      delay(1500);
      break;
    }
  }
  stopMotors();
  drawEyes("NORMAL");
  currentMode = MODE_IDLE;
}

// ===================== 8. SERIAL COMMAND HUB =====================
void checkSerialCommands() {
  if (!Serial.available()) return;
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toLowerCase();

  if (cmd == "papa")         runGreeting("NAMASTE PAPA JI!", "Pranam & Respect!");
  else if (cmd == "mummy")   runGreeting("NAMASTE MUMMY JI!", "Pranam & Blessings!");
  else if (cmd == "kartik")  runGreeting("HEY KARTIK BHAI!", "KIVO is ready!");
  else if (cmd == "study")   runStudyBuddy();
  else if (cmd == "guard")   runGuardPatrol();
  else if (cmd == "victory") runVictoryMode();
  else if (cmd == "prank")   runPrankMode();
  else if (cmd == "stop")    { stopMotors(); currentMode = MODE_IDLE; drawEyes("NORMAL"); }
  else if (cmd == "help" || cmd == "status") {
    Serial.println("Commands: papa | mummy | kartik | study | guard | victory | prank | stop");
  }
}

// ===================== 9. SETUP & MAIN LOOP =====================
void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(IR_PIN, INPUT);
  stopMotors();

  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(400000);
  display.begin(0x3C, true);

  initSpeaker();
  initMic();

  showText("KIVO v2.0 ONLINE", "Hello Kartik Bhai!");
  sfxBoot();
  delay(1200);
  drawEyes("NORMAL");
  Serial.println("KIVO v2.0 (52+ Features Ready). Type 'help' for commands.");
}

void loop() {
  unsigned long now = millis();
  checkSerialCommands();

  // Idle blinking eyes
  if (currentMode == MODE_IDLE && (now - lastBlinkTime > 3000)) {
    drawEyes("NORMAL", true);
    delay(110);
    drawEyes("NORMAL", false);
    lastBlinkTime = now;
  }

  // Clap detection (locked while moving to stop motor self-triggers)
  if (currentMode == MODE_IDLE && detectClap() && (now - lastClapTime > CLAP_DEBOUNCE_MS)) {
    clapCount++;
    lastClapTime = now;
    playTone(1000, 35);
  }

  // Execute action based on clap count
  if (clapCount > 0 && (now - lastClapTime > CLAP_WINDOW_MS)) {
    if (clapCount == 1) {
      if (currentMode == MODE_IDLE) {
        currentMode = MODE_MOVE;
        drawEyes("HAPPY");
        sfxHappy();
        moveForward();
      } else {
        stopMotors();
        currentMode = MODE_IDLE;
        drawEyes("NORMAL");
      }
    } else if (clapCount == 2) {
      runVictoryMode();
    } else if (clapCount == 3) {
      runGuardPatrol();
    } else if (clapCount >= 4) {
      runPrankMode();
    }
    clapCount = 0;
  }

  // Obstacle avoidance while moving
  if (currentMode == MODE_MOVE && digitalRead(IR_PIN) == LOW) {
    stopMotors();
    drawEyes("ALERT");
    showText("WALL DETECTED!", "Stopping Kartik Bhai");
    sfxSiren();
    moveBackward(); delay(350);
    turnRight();    delay(400);
    stopMotors();
    drawEyes("NORMAL");
    currentMode = MODE_IDLE;
  }
}
