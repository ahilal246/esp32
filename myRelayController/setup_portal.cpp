#include "setup_portal.h"

#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include "config.h"
#include "relays.h"
#include "time_keeper.h"
#include "web_page.h"

static_assert(sizeof(PHONE_HOTSPOT_PASSWORD) == 1 ||
                  (sizeof(PHONE_HOTSPOT_PASSWORD) - 1 >= 8 && sizeof(PHONE_HOTSPOT_PASSWORD) - 1 <= 63),
              "config.h: PHONE_HOTSPOT_PASSWORD needs 8 to 63 characters");
static_assert(SETUP_SECONDS >= 10 && SETUP_SECONDS <= 3600, "config.h: SETUP_SECONDS is 10..3600");

static const unsigned long CLOSE_AFTER_DONE_MS = 1500;

static WebServer server(80);
static bool isOpen = false;
static bool onPhone = false;   // on the phone's hotspot right now
static bool saved = false;
static unsigned long openedAt = 0;
static unsigned long savedAt = 0;

// ---- Pages --------------------------------------------------

static void sendPage() { server.send_P(200, "text/html", WEB_PAGE); }

// Everything the page shows, as JSON, e.g.
// {"left":163,"total":200,"time":"08:15:42","clock":"internet","start":"12:00",
//  "hasTimes":true,"relays":[{"on":true,"times":[8,0,18,0]}, ...]}
static void sendState() {
  int h = 0, m = 0, s = 0;
  bool known = timeNow(h, m, s);
  char text[16];

  String json = "{\"left\":";
  json += SETUP_SECONDS - portalSecondsPassed();
  json += ",\"total\":";
  json += SETUP_SECONDS;
  json += ",\"time\":";
  if (known) {
    snprintf(text, sizeof(text), "\"%02d:%02d:%02d\"", h, m, s);
    json += text;
  } else {
    json += "null";
  }
  json += ",\"clock\":\"";
  if (!known) json += "unknown";
  else if (timeFromInternet()) json += "internet";
  else json += "no-internet";
  snprintf(text, sizeof(text), "%02d:%02d", NO_INTERNET_HOUR, NO_INTERNET_MINUTE);
  json += "\",\"start\":\"";
  json += text;
  json += "\",\"hasTimes\":";
  json += relaysHaveTimes() ? "true" : "false";
  json += ",\"relays\":[";
  for (int n = 0; n < RELAY_COUNT; n++) {
    RelayTimes t = relayGetTimes(n);
    if (n > 0) json += ",";
    json += "{\"on\":";
    json += relayIsOn(n) ? "true" : "false";
    snprintf(text, sizeof(text), "%d,%d,%d,%d", t.onHour, t.onMinute, t.offHour, t.offMinute);
    json += ",\"times\":[";
    json += text;
    json += "]}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

// Toggle button on the page: POST /toggle  relay=1..4
static void toggleRelay() {
  long n = server.arg("relay").toInt();
  if (n < 1 || n > RELAY_COUNT) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  relayToggle(n - 1, "website");
  sendState();
}

// Reads one box of the page, e.g. "r2_off_m" = relay 2, OFF-Time minute.
// Only a whole number from 0 to "highest" is accepted.
static bool readBox(int relay, const char* box, const char* what, int highest,
                    uint8_t& value, String& error) {
  String text = server.arg("r" + String(relay + 1) + "_" + box);
  text.trim();
  bool ok = text.length() >= 1 && text.length() <= 2;
  for (unsigned int i = 0; ok && i < text.length(); i++) ok = isDigit(text[i]);
  if (ok && text.toInt() <= highest) {
    value = text.toInt();
    return true;
  }
  error = "Relay " + String(relay + 1) + " " + what + " must be a whole number from 0 to " +
          String(highest);
  return false;
}

// Done button: POST /save  r1_on_h, r1_on_m, r1_off_h, r1_off_m, r2_on_h, ...
static void saveTimes() {
  RelayTimes times[RELAY_COUNT];
  String error;
  for (int n = 0; n < RELAY_COUNT; n++) {
    bool ok = readBox(n, "on_h", "ON-Time hour", 23, times[n].onHour, error) &&
              readBox(n, "on_m", "ON-Time minute", 59, times[n].onMinute, error) &&
              readBox(n, "off_h", "OFF-Time hour", 23, times[n].offHour, error) &&
              readBox(n, "off_m", "OFF-Time minute", 59, times[n].offMinute, error);
    if (!ok) break;
  }
  if (error.length() > 0) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"" + error + "\"}");
    return;
  }
  if (!relaysSetTimes(times)) {
    server.send(500, "application/json",
                "{\"ok\":false,\"error\":\"the ESP32 could not store the times\"}");
    return;
  }
  saved = true;
  savedAt = millis();
  server.send(200, "application/json", "{\"ok\":true}");
}

// Any other address on the ESP32 leads to the setup page.
static void sendToPage() {
  server.sendHeader("Location", "http://" + server.client().localIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

static void closePortal(const char* why) {
  server.stop();
  if (WiFi.getMode() & WIFI_MODE_STA) WiFi.disconnect(true);   // leave the hotspot, WiFi off
  isOpen = false;
  onPhone = false;
  Serial.printf("Setup over (%s), WiFi is off\n", why);
}

// ---- Public functions ---------------------------------------

void portalBegin() {
  if (strlen(PHONE_HOTSPOT_NAME) == 0) {
    Serial.println("PHONE_HOTSPOT_NAME is empty in config.h: no setup, WiFi stays off");
    return;
  }
  WiFi.persistent(false);   // do not write the WiFi settings to flash every time
  // Join the phone's hotspot. If it is not there yet, the ESP32 keeps
  // trying by itself, so the hotspot can be switched on a bit later.
  WiFi.begin(PHONE_HOTSPOT_NAME, PHONE_HOTSPOT_PASSWORD);

  server.on("/", HTTP_GET, sendPage);
  server.on("/state", HTTP_GET, sendState);
  server.on("/toggle", HTTP_POST, toggleRelay);
  server.on("/save", HTTP_POST, saveTimes);
  server.on("/favicon.ico", HTTP_GET, [] { server.send(204); });
  server.onNotFound(sendToPage);
  server.begin();

  isOpen = true;
  openedAt = millis();
  Serial.printf("Setup for %d s: looking for the phone hotspot \"%s\"\n", SETUP_SECONDS,
                PHONE_HOTSPOT_NAME);
}

void portalLoop() {
  if (!isOpen) return;
  server.handleClient();

  bool joined = (WiFi.status() == WL_CONNECTED);
  if (joined && !onPhone) {
    Serial.printf("Joined the phone hotspot: open http://%s on your phone\n",
                  WiFi.localIP().toString().c_str());
  } else if (!joined && onPhone) {
    Serial.println("Lost the phone hotspot, trying to join again...");
  }
  onPhone = joined;

  if (saved && millis() - savedAt >= CLOSE_AFTER_DONE_MS) {
    closePortal("Done pressed");
  } else if (millis() - openedAt >= SETUP_SECONDS * 1000UL) {
    closePortal("setup time over");
  }
}

bool portalIsOpen() { return isOpen; }

bool portalOnPhone() { return onPhone; }

unsigned long portalSecondsPassed() {
  unsigned long seconds = (millis() - openedAt) / 1000;
  return seconds < SETUP_SECONDS ? seconds : SETUP_SECONDS;
}

bool portalJustSaved() { return saved && millis() - savedAt < 3000; }
