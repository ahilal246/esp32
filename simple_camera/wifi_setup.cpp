#include "wifi_setup.h"

#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "config.h"

static bool wasConnected = false;
static unsigned long lostSince = 0;

static void printAddress() {
  Serial.printf("Open on your phone:  http://%s\n", WiFi.localIP().toString().c_str());
  Serial.println("                 or  http://" CAMERA_NAME ".local");
}

void wifiBegin() {
  WiFi.setHostname(CAMERA_NAME);   // name shown in the phone's list of connected devices
  WiFi.mode(WIFI_STA);

  // Fixed address, if one is set in config.h
  IPAddress ip, gateway, subnet;
  if (ip.fromString(FIXED_IP)) {
    gateway.fromString(FIXED_GATEWAY);
    if (!subnet.fromString(FIXED_SUBNET)) subnet = IPAddress(255, 255, 255, 0);
    WiFi.config(ip, gateway, subnet, gateway);
  }

  WiFi.setAutoReconnect(true);     // comes back by itself if the hotspot drops
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  WiFi.setSleep(false);            // WiFi always awake: needed for smooth video

  Serial.print("Connecting to hotspot \"" WIFI_NAME "\"");
  for (int i = 1; WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print(".");
    if (i % 40 == 0) {
      Serial.println("\nStill trying. Is the hotspot on, on 2.4 GHz, and are the name and password in config.h right?");
    }
  }
  Serial.println(" connected");
  wasConnected = true;

  MDNS.begin(CAMERA_NAME);         // lets the phone open http://esp32cam.local
  MDNS.addService("http", "tcp", 80);
  printAddress();
}

void wifiLoop() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!wasConnected) {
      wasConnected = true;
      Serial.println("WiFi is back");
      printAddress();
    }
    return;
  }

  if (wasConnected) {
    wasConnected = false;
    lostSince = millis();
    Serial.println("WiFi lost, reconnecting...");
  }
  // It normally reconnects by itself. If it has not after 20 s, give it a push.
  if (millis() - lostSince > 20000) {
    lostSince = millis();
    WiFi.reconnect();
  }
}
