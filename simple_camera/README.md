# Simple camera (ESP32-CAM AI Thinker)

Shows the camera on your phone: full screen, landscape, 720p, up to 15
pictures per second. Nothing else on the page, no buttons. All LEDs on the
board are switched off. The board joins your phone's hotspot.

| File | What it is |
|---|---|
| `config.h` | **Your settings**: hotspot name and password, picture size |
| `simple_camera.ino` | The sketch: LEDs off, then camera, WiFi and the page |
| `wifi_setup.h` / `wifi_setup.cpp` | Joins your phone's hotspot. No need to edit |
| `camera.h` / `camera.cpp` | Starts the camera. No need to edit |
| `web_server.h` / `web_server.cpp` | The full screen page and the video. No need to edit |

## Setup

1. Set your phone's hotspot to **2.4 GHz** (the ESP32 can't use 5 GHz):
   - iPhone: Settings → Personal Hotspot → turn on **Maximize Compatibility**
   - Android: Hotspot settings → Band → **2.4 GHz**
2. Put the hotspot name and password in `config.h`.
3. Arduino IDE: Tools → Board → **AI Thinker ESP32-CAM**, then upload.
   No extra libraries needed.
4. Open the Serial Monitor at 115200. It prints the address, e.g.
   `Open on your phone:  http://172.20.10.3`

## Watching

Open the address in the phone's browser: `http://esp32cam.local`, or the
IP address from the Serial Monitor.

- Hold the phone sideways. If you hold it upright, the picture is turned so
  it still fills the screen; turn the phone to the left to watch.
- **Android:** tap the picture once for real full screen (hides the browser
  bar, stays in landscape). Swipe back to leave.
- **iPhone:** Safari can't hide its bars on a web page. Share →
  **Add to Home Screen**, then open it from there for full screen.
- One phone at a time. A second phone waits until the first closes the page.
- If the camera restarts, the WiFi drops or the screen was off, the page
  reconnects by itself.

### Finding the address

- `http://esp32cam.local` works on iPhones and on many newer Android phones.
- If it doesn't, use the IP address. The Serial Monitor prints it at every
  start. Some Android phones also show it under hotspot → connected devices
  (look for `esp32cam`), or use a network scanner app.
- **iPhone tip:** the iPhone hotspot always uses `172.20.10.x`, so you can
  give the camera a fixed address that never changes. In `config.h`:
  ```cpp
  #define FIXED_IP       "172.20.10.10"
  #define FIXED_GATEWAY  "172.20.10.1"
  #define FIXED_SUBNET   "255.255.255.240"
  ```
  Then the link is always `http://172.20.10.10`. (Many Android phones change
  their hotspot addresses, so leave `FIXED_IP` as `""` there.)

## Speed: 720p and 15 fps

The camera chip on the AI Thinker board (OV2640) can make at most
**12.5 pictures per second at 720p**. That is a limit of the camera itself,
not of the code: at 800x600 and smaller it makes 25. (Measured by the
[ESP32-CAM_MJPEG2SD](https://github.com/s60sc/ESP32-CAM_MJPEG2SD) project.)
The sketch is capped at 15, so at 720p expect about 10–12.

- A smooth 15 matters more than 720p? Set `CAMERA_SIZE` to `FRAMESIZE_SVGA`
  (800x600).
- The video stutters? Keep the phone close to the camera, or set
  `CAMERA_QUALITY` to 15–20 (smaller pictures).

Every 5 seconds the Serial Monitor shows the real speed, e.g.
`Video: 12.3 fps, 54 KB per picture`.

## Settings (`config.h`)

| Setting | Meaning |
|---|---|
| `WIFI_NAME` / `WIFI_PASSWORD` | Your phone's hotspot |
| `CAMERA_NAME` | `http://esp32cam.local`, and the name in the hotspot's device list |
| `FIXED_IP` / `FIXED_GATEWAY` / `FIXED_SUBNET` | Optional fixed address. `""` = automatic |
| `CAMERA_SIZE` | `FRAMESIZE_HD` 1280x720 (720p), `FRAMESIZE_SVGA` 800x600, `FRAMESIZE_VGA` 640x480 |
| `CAMERA_FPS` | Pictures per second, at most |
| `CAMERA_QUALITY` | 10 = sharp but big … 30 = rough but small |
| `CAMERA_UPSIDE_DOWN` | `true` if the picture is upside down |
| `CAMERA_MIRROR` | `true` if left and right are swapped |
| `FILL_SCREEN` | `false` = whole picture, black bars at the sides. `true` = fills the screen, cuts a bit off the top and bottom |

## LEDs

- The white flash LED (GPIO 4) and the small red LED on the back (GPIO 33)
  are switched off as the very first thing.
- While the board boots, before the sketch runs, the flash LED can glow
  for a moment. Code can't reach it that early.
- An LED that is wired straight to power (for example on some USB
  programmer boards) can't be switched off by code.

## If something goes wrong

| Serial Monitor shows | Fix |
|---|---|
| Dots forever after `Connecting to hotspot` | Is the hotspot on, on 2.4 GHz, and are name and password right? Still nothing: set the hotspot security to WPA2. iPhone: keep the Personal Hotspot screen open while the camera connects |
| `Camera failed to start` | Push the camera's ribbon cable in fully and close the latch |
| `Brownout detector was triggered` | The power is too weak. Use a good 5 V supply (2 A) on the 5V pin, short cable |
| `no PSRAM found` | Tools → Board → **AI Thinker ESP32-CAM** |
| Page opens but stays black | Another phone or tab is already watching. Close it |

The bare video, for VLC or OBS: `http://<address>:81/stream`
