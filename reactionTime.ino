#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ── Pin definitions ──────────────────────────────────────────
const int LED_PIN    = 4;
const int BUTTON_PIN = 8;

// ── OLED setup ───────────────────────────────────────────────
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ── Game state ────────────────────────────────────────────────
enum GameState { WAITING, READY, RESULT };
GameState state = WAITING;

unsigned long ledOnTime    = 0;
unsigned long reactionTime = 0;
unsigned long bestTime     = 9999;

// ── Setup ─────────────────────────────────────────────────────
void setup() {
  pinMode(LED_PIN,    OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("OLED not found — check wiring"));
    while (true);
  }

  display.clearDisplay();
  showWelcome();
  randomSeed(analogRead(A0));
}

// ── Main loop ─────────────────────────────────────────────────
void loop() {
  bool buttonPressed = (digitalRead(BUTTON_PIN) == LOW);

  switch (state) {

    case WAITING:
      if (buttonPressed) break;

      {
        unsigned long delayMs = random(1000, 4001);
        showGetReady();

        unsigned long start = millis();
        while (millis() - start < delayMs) {
          if (digitalRead(BUTTON_PIN) == LOW) {
            showTooEarly();
            waitForRelease();
            return;
          }
        }

        digitalWrite(LED_PIN, HIGH);
        ledOnTime = millis();
        state = READY;
      }
      break;

    case READY:
      if (buttonPressed) {
        reactionTime = millis() - ledOnTime;
        digitalWrite(LED_PIN, LOW);
        if (reactionTime < bestTime) bestTime = reactionTime;
        showResult(reactionTime, bestTime);
        waitForRelease();
        state = RESULT;
      }
      break;

    case RESULT:
      if (buttonPressed) {
        waitForRelease();
        state = WAITING;
        showWelcome();
      }
      break;
  }
}

// ── Display helpers ───────────────────────────────────────────

void showWelcome() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(20, 8);
  display.print(F("REACTION GAME"));
  drawDivider(20);
  display.setCursor(10, 28);
  display.print(F("Press button"));
  display.setCursor(10, 40);
  display.print(F("to start!"));
  display.display();
}

void showGetReady() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(28, 8);
  display.print(F("GET READY..."));
  drawDivider(20);
  display.setCursor(15, 32);
  display.print(F("Wait for the LED!"));
  display.display();
}

void showTooEarly() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(22, 8);
  display.print(F("TOO EARLY!"));
  drawDivider(20);
  display.setCursor(0, 32);
  display.print(F("Wait for the LED!"));
  display.setCursor(0, 46);
  display.print(F("Press to try again"));
  display.display();
}

void showResult(unsigned long t, unsigned long best) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(20, 2);
  display.print(F("REACTION TIME"));
  drawDivider(13);
  display.setTextSize(2);
  display.setCursor(14, 20);
  display.print(t);
  display.print(F(" ms"));
  display.setTextSize(1);
  display.setCursor(0, 44);
  display.print(ratingLabel(t));
  display.setCursor(0, 56);
  display.print(F("Best: "));
  display.print(best);
  display.print(F("ms"));
  display.display();
}

// ── Helpers ───────────────────────────────────────────────────

void drawDivider(int y) {
  display.drawFastHLine(0, y, SCREEN_WIDTH, SSD1306_WHITE);
}

const char* ratingLabel(unsigned long t) {
  if (t < 150) return "Incredible!";
  if (t < 200) return "Lightning fast!";
  if (t < 250) return "Great!";
  if (t < 350) return "Good";
  if (t < 500) return "Average";
  return "Keep practicing!";
}

void waitForRelease() {
  while (digitalRead(BUTTON_PIN) == LOW) delay(10);
  delay(50);
}