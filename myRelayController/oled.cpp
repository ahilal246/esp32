#include "oled.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <Wire.h>
#include "config.h"
#include "relays.h"
#include "setup_portal.h"
#include "time_keeper.h"

static Adafruit_SSD1306 screen(128, 64, &Wire, -1);
static bool screenFound = false;
static unsigned long lastDraw = 0;

// Text in the default font is 6 pixels wide per letter (size 1).
static void printCentered(const char* text, int y, int size) {
  screen.setTextSize(size);
  screen.setCursor((128 - (int)strlen(text) * 6 * size) / 2, y);
  screen.print(text);
  screen.setTextSize(1);
}

static void printRight(const char* text, int y) {
  screen.setCursor(128 - (int)strlen(text) * 6, y);
  screen.print(text);
}

// "12:34:56", or "--:--:--" while the time is not known yet.
static void clockText(char* text, size_t size) {
  int h, m, s;
  if (timeNow(h, m, s)) snprintf(text, size, "%02d:%02d:%02d", h, m, s);
  else snprintf(text, size, "--:--:--");
}

// Relay box: white with black text when ON, outline when OFF.
static void drawRelayBox(int n, int x, int y, int w, int h, const char* line1, const char* line2) {
  bool on = relayIsOn(n);
  if (on) screen.fillRoundRect(x, y, w, h, 3, SSD1306_WHITE);
  else screen.drawRoundRect(x, y, w, h, 3, SSD1306_WHITE);
  screen.setTextColor(on ? SSD1306_BLACK : SSD1306_WHITE);
  // Letters are 7 pixels tall; lines are 9 pixels apart.
  int textHeight = line2 ? 7 + 9 : 7;
  int top = y + 1 + (h - 2 - textHeight) / 2;
  screen.setCursor(x + (w - (int)strlen(line1) * 6) / 2 + 1, top);
  screen.print(line1);
  if (line2) {
    screen.setCursor(x + (w - (int)strlen(line2) * 6) / 2 + 1, top + 9);
    screen.print(line2);
  }
  screen.setTextColor(SSD1306_WHITE);
}

// ---- Setup time: 0..200 s, phone hotspot, page address ---------
static void drawSetupScreen() {
  unsigned long passed = portalSecondsPassed();
  char text[32];

  screen.setCursor(0, 0);
  screen.print("SETUP");
  snprintf(text, sizeof(text), "%lus / %ds", passed, SETUP_SECONDS);
  printRight(text, 0);

  screen.drawRect(0, 10, 128, 6, SSD1306_WHITE);   // progress bar
  screen.fillRect(2, 12, (int)(124 * passed / SETUP_SECONDS), 2, SSD1306_WHITE);

  screen.setCursor(0, 20);
  if (strlen(PHONE_HOTSPOT_NAME) <= 14) screen.print("Phone: ");   // long names: name only
  screen.print(PHONE_HOTSPOT_NAME);
  if (portalOnPhone()) {
    screen.setCursor(0, 30);
    screen.print("Open: ");                  // the address of the setup page
    screen.print(WiFi.localIP());
    screen.setCursor(0, 40);
    screen.print(timeFromInternet() ? "Time: from internet" : "Time: getting...");
  } else {
    screen.setCursor(0, 30);
    screen.print("Turn its hotspot on");
    screen.setCursor(0, 40);
    screen.print("Searching...");
  }

  clockText(text, sizeof(text));
  screen.setCursor(0, 55);
  screen.print(text);
  for (int n = 0; n < RELAY_COUNT; n++) {
    char number[2] = {(char)('1' + n), 0};
    drawRelayBox(n, 84 + n * 11, 53, 10, 11, number, nullptr);
  }
}

// ---- Normal running: clock, next switch, 4 relays ------------
static void drawRunScreen() {
  char text[32];

  screen.setCursor(0, 0);
  if (timeFromInternet()) {
    screen.print("Internet time");
  } else {
    snprintf(text, sizeof(text), "No internet (%02d:%02d)", NO_INTERNET_HOUR, NO_INTERNET_MINUTE);
    screen.print(text);
  }

  clockText(text, sizeof(text));
  printCentered(text, 13, 2);

  int relay, hour, minute;
  bool turnsOn;
  if (relayNextSwitch(relay, turnsOn, hour, minute)) {
    snprintf(text, sizeof(text), "Next: R%d %s at %02d:%02d", relay + 1, turnsOn ? "ON" : "OFF", hour, minute);
  } else if (!relaysHaveTimes()) {
    snprintf(text, sizeof(text), "No times set yet");
  } else {
    snprintf(text, sizeof(text), "No timers set");
  }
  printCentered(text, 33, 1);

  for (int n = 0; n < RELAY_COUNT; n++) {
    char name[3] = {'R', (char)('1' + n), 0};
    drawRelayBox(n, n * 32, 44, 31, 20, name, relayIsOn(n) ? "ON" : "OFF");
  }
}

static void drawSavedScreen() {
  printCentered("Saved!", 14, 2);
  printCentered("Relays follow the", 40, 1);
  printCentered("new times", 50, 1);
}

// ---- Public functions ---------------------------------------

void oledBegin() {
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.beginTransmission(OLED_ADDRESS);
  screenFound = (Wire.endTransmission() == 0) &&
                screen.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS, true, false);
  if (!screenFound) {
    Serial.println("OLED not found (check wiring and OLED_ADDRESS). Everything else still works.");
    return;
  }
  screen.setTextWrap(false);
  screen.setTextColor(SSD1306_WHITE);
  screen.clearDisplay();
  screen.display();
}

void oledLoop() {
  if (!screenFound || millis() - lastDraw < 200) return;   // 5 pictures per second
  lastDraw = millis();

  screen.clearDisplay();
  screen.setTextSize(1);
  screen.setTextColor(SSD1306_WHITE);
  if (portalJustSaved()) drawSavedScreen();
  else if (portalIsOpen()) drawSetupScreen();
  else drawRunScreen();
  screen.display();
}
