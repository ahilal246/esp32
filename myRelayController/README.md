# Relay Controller (ESP32 + 4 relays + OLED)

Switches 4 relays ON and OFF at the times you choose. You type the times
on your phone, the ESP32 remembers them, and it gets the clock from the
internet.

| Your notes | What it does |
|---|---|
| 1. WiFi on for 200 s, OLED counts 0 s → 200 s | After power-on the ESP32 makes its own WiFi **RelayController** for 200 s. The OLED shows `SETUP 36s / 200s` with a bar |
| 2. Give the times on the website | Join that WiFi with your phone and the page opens. Each relay has **ON-Time** `hr : min` and **OFF-Time** `hr : min` |
| 3. Done saves the times, also when the power is off, and ends the 200 s | **Done** stores the times in the ESP32's flash and switches the setup WiFi off |
| 4. Hour 0–23, minute 0–60 only | The page refuses anything but hour 0–23 and minute 0–59 (minute 60 is already the next hour), and the ESP32 checks again |
| 5. Time from the internet, relays switch | The clock comes from the internet through your home WiFi. Each relay turns ON at its ON-Time and OFF at its OFF-Time |
| 6. Buttons toggle the 4 relays | 4 push buttons on the board, plus an ON/OFF switch per relay on the page |
| 7. No internet → time is 12:00 | Without internet the clock starts at 12:00 at power-on |

## Files

| File | What it is |
|---|---|
| `config.h` | **Your settings**: home WiFi, time zone, setup WiFi, pins |
| `myRelayController.ino` | The sketch: starts everything and keeps it running |
| `relays.h` / `relays.cpp` | The relays and their ON/OFF times (saved in flash). No need to edit |
| `buttons.h` / `buttons.cpp` | The 4 push buttons. No need to edit |
| `time_keeper.h` / `time_keeper.cpp` | Clock from the internet, 12:00 without. No need to edit |
| `setup_portal.h` / `setup_portal.cpp` | Setup WiFi and website for the first 200 s. No need to edit |
| `web_page.h` | The page itself. Only edit the `NAMES` line to rename the relays |
| `oled.h` / `oled.cpp` | The OLED screen. No need to edit |

## Parts

- ESP32-WROOM dev board ("ESP32 DevKit")
- 4-channel relay board, 5 V
- SSD1306 OLED 128x64, I2C (4 pins)
- 4 push buttons
- 5 V power (USB is fine)

## Wiring

| Part | ESP32 pin |
|---|---|
| Relay board VCC / GND | 5V (VIN) / GND |
| Relay board IN1 / IN2 / IN3 / IN4 | GPIO 32 / 33 / 25 / 26 |
| OLED VCC / GND | 3V3 / GND |
| OLED SDA / SCL | GPIO 21 / 22 |
| Button 1 / 2 / 3 / 4 | GPIO 19 / 18 / 17 / 16 |
| Other leg of every button | GND |

The buttons need no resistors (the ESP32's own pull-ups are used). Every
pin can be changed in section 4 of `config.h`.

If the relays switch mains voltage, keep those wires well away from the
ESP32 and unplug everything before you touch them.

## Arduino IDE

1. **Boards Manager** → install **esp32** by Espressif Systems.
2. **Library Manager** → install **Adafruit SSD1306** and click
   *Install all* (it also brings Adafruit GFX and Adafruit BusIO).
3. Open `myRelayController.ino`.
4. In `config.h` fill in `WIFI_NAME`, `WIFI_PASSWORD` and `TIME_ZONE`.
5. Tools → Board → **ESP32 Dev Module**, choose the port, Upload.
6. Serial Monitor at 115200 shows what it is doing.

## Using it

1. Switch the ESP32 on. The OLED shows the setup screen and counts to 200 s.
2. On your phone join WiFi **RelayController**, password **relay1234**.
   The page usually opens by itself; if not, open **http://192.168.4.1**.
3. Type the ON-Time and OFF-Time of each relay (24-hour clock) and press **Done**.
4. "Saved!" appears, the setup WiFi switches off and the relays follow the
   new times.

Without Done, the setup WiFi switches off after 200 s and the saved times
stay as they were. To change the times later, switch the ESP32 off and on
again (or press its EN/RST button): you get another 200 s, and the page
shows the saved times.

### Timer rules

| ON-Time | OFF-Time | The relay is ON |
|---|---|---|
| 08:00 | 18:00 | every day from 08:00 to 18:00 |
| 22:00 | 06:00 | over midnight, from 22:00 to 06:00 |
| 07:00 | 07:00 | never by itself: the same time twice means no timer, buttons only |

- A relay switches at its ON-Time and at its OFF-Time.
- When the clock is first known after power-on, and right after Done, each
  relay goes straight to what its times say. Switched on at 10:00 with
  08:00–18:00, the relay is ON at once.
- A button press flips a relay, and it stays that way until that relay's
  next ON-Time or OFF-Time.
- After a power cut all relays start OFF and then follow their times.

### Buttons

Each press of button 1–4 toggles relay 1–4 ON ↔ OFF, at any time, with or
without WiFi. During the setup time the page has the same ON/OFF switch
for every relay, and shows button presses within a second.

### Clock

- At power-on the ESP32 joins your home WiFi for up to 30 s and asks a time
  server, then switches that WiFi off again.
- Without internet (no WiFi, wrong password, router off) the clock starts
  at **12:00**. It tries the internet again every 10 minutes and switches
  to the real time as soon as it gets it.
- With internet it reads the time again every 24 hours.
- Internet time is UTC, so set `TIME_ZONE` in `config.h`. The page warns you
  if the ESP32 time and your phone's time are not the same.
- No home WiFi at all? Set `WIFI_NAME` to `""`; the clock then always starts
  at 12:00.

### OLED

| Screen | Shows |
|---|---|
| Setup (first 200 s) | `SETUP 36s / 200s`, bar, WiFi name, password, address, clock, relays 1–4 |
| Running | `Internet time` or `No internet (12:00)`, big clock, next switch (`Next: R1 ON at 08:00`), R1–R4 (white = ON) |
| Saved! | For 3 s after Done |

### Serial Monitor

```
Setup website for 200 s: join WiFi "RelayController" (password "relay1234"), open http://192.168.4.1
Getting internet time through WiFi "MyHome"...
WiFi "MyHome" joined, asking pool.ntp.org for the time
Internet time: 07:59:46
Relay 1 ON  (ON-Time)
Relay 3 ON  (button)
```

## Settings in `config.h`

| Setting | Meaning |
|---|---|
| `WIFI_NAME`, `WIFI_PASSWORD` | Your home WiFi, only used for the time (2.4 GHz) |
| `TIME_ZONE` | Your time zone, e.g. `"IST-5:30"` for India. More examples in `config.h` |
| `HOTSPOT_NAME`, `HOTSPOT_PASSWORD` | The setup WiFi (password 8–63 characters) |
| `SETUP_SECONDS` | How long the setup WiFi stays on after power-on (200) |
| `RELAY_PINS`, `BUTTON_PINS` | Pins of relays 1–4 and buttons 1–4 |
| `RELAY_ON_WHEN_LOW` | `true` for most relay boards. `false` if ON and OFF are the wrong way round |
| `OLED_SDA`, `OLED_SCL`, `OLED_ADDRESS` | OLED pins and address (`0x3C`, some screens `0x3D`) |
| `NO_INTERNET_HOUR`, `NO_INTERNET_MINUTE` | Start time without internet (12:00) |
| `TIME_UPDATE_HOURS` | Read the internet time again every … hours (24) |
| `NO_INTERNET_RETRY_MINUTES` | Without internet, try again every … minutes (10) |

## If something is wrong

| Problem | Fix |
|---|---|
| OLED stays dark | Check 3V3, GND, SDA 21, SCL 22. If Serial Monitor says `OLED not found`, try `OLED_ADDRESS 0x3D` |
| Relays are ON when the screen says OFF | Set `RELAY_ON_WHEN_LOW` to `false` |
| `No internet (12:00)` although you have WiFi | Check `WIFI_NAME` and `WIFI_PASSWORD` (capital letters count). The ESP32 only uses 2.4 GHz WiFi |
| The time is some hours off | Set `TIME_ZONE` |
| The setup WiFi is not there | It is only on for 200 s after power-on. Switch the ESP32 off and on |
| The page does not open by itself | Open http://192.168.4.1. If the phone says "no internet", choose to stay connected |
| The page is slow in the first 30 s | The ESP32 is joining your home WiFi at the same time. Wait a moment |
| Upload says the sketch is too big | Tools → Partition Scheme → **Huge APP** |
