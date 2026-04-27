#include <Arduino.h>
#include <USB.h>
#include <USBHIDKeyboard.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ============= HARDWARE CONFIG =============
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

USBHIDKeyboard Keyboard;

// VERIFY THESE GPIO ASSIGNMENTS AGAINST YOUR KICAD SCHEMATIC
const int KEY_PINS[9] = {4, 5, 6, 7, 12, 13, 14, 15, 16};
const int ENC_A = 18;
const int ENC_B = 19;
const int ENC_SW = 20;

#define SDA_PIN 21
#define SCL_PIN 22

// ============= STATE =============
int currentLayer = 0;
const char* LAYER_NAMES[] = {"DEV", "VARIGATE", "FOCUS"};
const int NUM_LAYERS = 3;

bool pomodoroActive = false;
unsigned long pomodoroStart = 0;
const unsigned long POMODORO_LENGTH = 25 * 60 * 1000;

bool lastKeyState[9] = {HIGH, HIGH, HIGH, HIGH, HIGH, HIGH, HIGH, HIGH, HIGH};
unsigned long lastDebounceTime[9] = {0};
const unsigned long DEBOUNCE_DELAY = 30;

int lastEncA = HIGH;
bool lastEncSW = HIGH;
unsigned long lastEncDebounce = 0;

unsigned long lastDisplayUpdate = 0;
char displayMessage[32] = "";
unsigned long messageDisplayUntil = 0;

// ============= FORWARD DECLARATIONS =============
// (These are needed in .cpp but not in .ino — Arduino IDE auto-generates them)
void handleKeyPress(int keyIndex);
void handleDevLayer(int key);
void handleVarigateLayer(int key);
void handleFocusLayer(int key);
void handleEncoder();
void pressKey(uint8_t key);
void pressEnter();
void typeString(const char* str);
void openURL(const char* url);
void runScript(const char* cmd);
void showMessage(const char* msg);
void updateDisplay();

// ============= SETUP =============
void setup() {
  Serial.begin(115200);
  
  for (int i = 0; i < 9; i++) {
    pinMode(KEY_PINS[i], INPUT_PULLUP);
  }
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(ENC_SW, INPUT_PULLUP);
  
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED failed");
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  
  display.setTextSize(2);
  display.setCursor(15, 20);
  display.println("VariPad");
  display.display();
  delay(1500);
  
  Keyboard.begin();
  USB.begin();
  
  updateDisplay();
}

// ============= MAIN LOOP =============
void loop() {
  for (int i = 0; i < 9; i++) {
    bool state = digitalRead(KEY_PINS[i]);
    
    if (state != lastKeyState[i]) {
      lastDebounceTime[i] = millis();
    }
    
    if ((millis() - lastDebounceTime[i]) > DEBOUNCE_DELAY) {
      if (state == LOW && lastKeyState[i] == HIGH) {
        handleKeyPress(i);
      }
    }
    
    lastKeyState[i] = state;
  }
  
  handleEncoder();
  
  bool encState = digitalRead(ENC_SW);
  if (encState == LOW && lastEncSW == HIGH && (millis() - lastEncDebounce > 200)) {
    currentLayer = (currentLayer + 1) % NUM_LAYERS;
    showMessage("LAYER:");
    updateDisplay();
    lastEncDebounce = millis();
  }
  lastEncSW = encState;
  
  if (millis() - lastDisplayUpdate > 1000) {
    updateDisplay();
    lastDisplayUpdate = millis();
  }
  
  delay(1);
}

// ============= KEY HANDLING =============
void handleKeyPress(int keyIndex) {
  switch (currentLayer) {
    case 0: handleDevLayer(keyIndex); break;
    case 1: handleVarigateLayer(keyIndex); break;
    case 2: handleFocusLayer(keyIndex); break;
  }
}

// ============= LAYER 1: DEV / CLAUDE CODE =============
void handleDevLayer(int key) {
  switch (key) {
    case 0: // K1: Launch claude
      typeString("claude");
      pressEnter();
      showMessage("claude");
      break;
    case 1: // K2: Accept (Tab)
      pressKey(KEY_TAB);
      showMessage("Accept");
      break;
    case 2: // K3: Reject (Esc)
      pressKey(KEY_ESC);
      showMessage("Reject");
      break;
    case 3: // K4: /clear
      typeString("/clear");
      pressEnter();
      showMessage("/clear");
      break;
    case 4: // K5: Up arrow + Enter (run last cmd)
      pressKey(KEY_UP_ARROW);
      delay(50);
      pressEnter();
      showMessage("Last cmd");
      break;
    case 5: // K6: Toggle terminal in VS Code (Ctrl+`)
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press('`');
      delay(20);
      Keyboard.releaseAll();
      showMessage("Terminal");
      break;
    case 6: // K7: git status
      typeString("git status");
      pressEnter();
      showMessage("git stat");
      break;
    case 7: // K8: git add + commit prompt
      typeString("git add . && git commit -m \"");
      showMessage("git add");
      break;
    case 8: // K9: git push
      typeString("git push");
      pressEnter();
      showMessage("git push");
      break;
  }
}

// ============= LAYER 2: VARIGATE / BC =============
void handleVarigateLayer(int key) {
  switch (key) {
    case 0: // K1: Open BC sandbox
      openURL("https://businesscentral.dynamics.com/sandbox-url");
      showMessage("BC Sand");
      break;
    case 1: // K2: Open BC production
      openURL("https://businesscentral.dynamics.com/prod-url");
      showMessage("BC Prod");
      break;
    case 2: // K3: Run CCAI Report Tool
      // Use Win+R to open Run dialog, then path
      Keyboard.press(KEY_LEFT_GUI);
      Keyboard.press('r');
      delay(50);
      Keyboard.releaseAll();
      delay(200);
      typeString("C:\\Path\\To\\CCAI_Report_Tool.exe");
      pressEnter();
      showMessage("CCAI");
      break;
    case 3: // K4: Open localhost portal
      openURL("http://localhost:5000");
      showMessage("Portal");
      break;
    case 4: // K5: Run BC OData pull script
      runScript("python C:\\scripts\\bc_odata.py");
      showMessage("OData");
      break;
    case 5: // K6: Run agent script
      runScript("python C:\\scripts\\agent_run.py");
      showMessage("Agent");
      break;
    case 6: // K7: Reserved for another script
      runScript("python C:\\scripts\\custom.py");
      showMessage("Script");
      break;
    case 7: // K8: Open Azure portal
      openURL("https://portal.azure.com");
      showMessage("Azure");
      break;
    case 8: // K9: Open Anthropic Console
      openURL("https://console.anthropic.com");
      showMessage("Anthr.");
      break;
  }
}

// ============= LAYER 3: FOCUS / MEETING =============
void handleFocusLayer(int key) {
  switch (key) {
    case 0: // K1: Mute mic (Teams: Ctrl+Shift+M)
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_LEFT_SHIFT);
      Keyboard.press('m');
      delay(20);
      Keyboard.releaseAll();
      showMessage("Mute");
      break;
    case 1: // K2: Toggle camera (Teams: Ctrl+Shift+O)
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_LEFT_SHIFT);
      Keyboard.press('o');
      delay(20);
      Keyboard.releaseAll();
      showMessage("Camera");
      break;
    case 2: // K3: Raise hand (Teams: Ctrl+Shift+K)
      Keyboard.press(KEY_LEFT_CTRL);
      Keyboard.press(KEY_LEFT_SHIFT);
      Keyboard.press('k');
      delay(20);
      Keyboard.releaseAll();
      showMessage("Hand");
      break;
    case 3: // K4: Start Pomodoro
      pomodoroActive = !pomodoroActive;
      pomodoroStart = millis();
      showMessage(pomodoroActive ? "Pomo ON" : "Pomo OFF");
      break;
    case 4: // K5: DND toggle (Win+Alt+D in modern Windows)
      Keyboard.press(KEY_LEFT_GUI);
      Keyboard.press(KEY_LEFT_ALT);
      Keyboard.press('d');
      delay(20);
      Keyboard.releaseAll();
      showMessage("DND");
      break;
    case 5: // K6: Screenshot region (Win+Shift+S)
      Keyboard.press(KEY_LEFT_GUI);
      Keyboard.press(KEY_LEFT_SHIFT);
      Keyboard.press('s');
      delay(20);
      Keyboard.releaseAll();
      showMessage("Screen");
      break;
    case 6: // K7: Open calendar
      openURL("https://outlook.office.com/calendar/");
      showMessage("Cal");
      break;
    case 7: // K8: New note (Sticky Notes — Win+R + stikynot)
      Keyboard.press(KEY_LEFT_GUI);
      Keyboard.press('r');
      delay(50);
      Keyboard.releaseAll();
      delay(200);
      typeString("stikynot");
      pressEnter();
      showMessage("Note");
      break;
    case 8: // K9: Lock screen
      Keyboard.press(KEY_LEFT_GUI);
      Keyboard.press('l');
      delay(20);
      Keyboard.releaseAll();
      showMessage("Lock");
      break;
  }
}

// ============= ENCODER =============
void handleEncoder() {
  int currentA = digitalRead(ENC_A);
  int currentB = digitalRead(ENC_B);
  
  if (currentA != lastEncA && currentA == LOW) {
    bool clockwise = (currentB == HIGH);
    
    switch (currentLayer) {
      case 0: // Dev: scroll terminal history
        if (clockwise) {
          pressKey(KEY_DOWN_ARROW);
        } else {
          pressKey(KEY_UP_ARROW);
        }
        break;
      case 1: // Varigate: volume
        if (clockwise) {
          // Volume up consumer control would need different lib
          // Using F18 as placeholder
          pressKey(KEY_F18);
        } else {
          pressKey(KEY_F19);
        }
        break;
      case 2: // Focus: brightness
        if (clockwise) {
          pressKey(KEY_F14); // Mac brightness up
        } else {
          pressKey(KEY_F15); // Mac brightness down
        }
        break;
    }
  }
  
  lastEncA = currentA;
}

// ============= HELPERS =============
void pressKey(uint8_t key) {
  Keyboard.press(key);
  delay(20);
  Keyboard.release(key);
}

void pressEnter() {
  Keyboard.press(KEY_RETURN);
  delay(20);
  Keyboard.release(KEY_RETURN);
}

void typeString(const char* str) {
  Keyboard.print(str);
}

void openURL(const char* url) {
  // Win+R to open Run dialog, then paste URL
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press('r');
  delay(50);
  Keyboard.releaseAll();
  delay(200);
  Keyboard.print(url);
  pressEnter();
}

void runScript(const char* cmd) {
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press('r');
  delay(50);
  Keyboard.releaseAll();
  delay(200);
  Keyboard.print(cmd);
  pressEnter();
}

void showMessage(const char* msg) {
  strncpy(displayMessage, msg, 31);
  messageDisplayUntil = millis() + 1500;
  updateDisplay();
}

// ============= DISPLAY =============
void updateDisplay() {
  display.clearDisplay();
  
  // Top: Layer name
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.print(LAYER_NAMES[currentLayer]);
  
  // Top-right: Clock placeholder (would need RTC or NTP for real time)
  display.setTextSize(1);
  display.setCursor(95, 0);
  unsigned long sec = millis() / 1000;
  display.printf("%02lu:%02lu", (sec / 60) % 60, sec % 60);
  
  // Middle: Recent action message
  if (millis() < messageDisplayUntil && strlen(displayMessage) > 0) {
    display.setTextSize(2);
    display.setCursor(0, 25);
    display.print(displayMessage);
  }
  
  // Bottom: Pomodoro status if active
  if (pomodoroActive) {
    unsigned long elapsed = (millis() - pomodoroStart) / 1000;
    unsigned long remaining = (POMODORO_LENGTH / 1000) - elapsed;
    if (remaining > 0) {
      display.setTextSize(1);
      display.setCursor(0, 55);
      display.printf("Pomo: %lu:%02lu", remaining / 60, remaining % 60);
    } else {
      display.setCursor(0, 55);
      display.print("Pomo Done!");
      pomodoroActive = false;
    }
  }
  
  display.display();
}