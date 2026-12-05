// ============================================================
//  SETTINGS  -  this is the only file you need to change
// ============================================================
#pragma once

// ---- 1. Your phone's hotspot -------------------------------
// The ESP32 only works with 2.4 GHz WiFi:
//   iPhone:  Settings > Personal Hotspot > turn ON "Maximize Compatibility"
//   Android: Hotspot settings > Band > 2.4 GHz
#define WIFI_NAME      "your-hotspot-name"
#define WIFI_PASSWORD  "your-hotspot-password"

// ---- 2. Address of the camera ------------------------------
// On the phone open  http://esp32cam.local  or the IP address that the
// Serial Monitor (115200) prints when the board starts.
#define CAMERA_NAME    "esp32cam"   // also the name in the hotspot's device list

// Optional fixed IP address, so the link never changes.
// Leave FIXED_IP as "" and the phone gives the camera an address by itself.
// iPhone hotspot example:  "172.20.10.10"   "172.20.10.1"   "255.255.255.240"
#define FIXED_IP       ""
#define FIXED_GATEWAY  ""                 // the phone's own address
#define FIXED_SUBNET   "255.255.255.0"

// ---- 3. Picture --------------------------------------------
#define CAMERA_SIZE         FRAMESIZE_HD  // 1280x720 (720p). FRAMESIZE_SVGA = 800x600
#define CAMERA_FPS          15            // pictures per second, at most
#define CAMERA_QUALITY      12            // 10 = sharp but big ... 30 = rough but small
#define CAMERA_UPSIDE_DOWN  false         // true if the picture is upside down
#define CAMERA_MIRROR       false         // true if left and right are swapped
#define FILL_SCREEN         false         // true = no black bars, but a bit of the
                                          // top and bottom is cut off
