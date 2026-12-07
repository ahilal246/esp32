# Relay Controller (ESP32 + 4 relays + OLED)

Switches 4 relays ON and OFF at the times you choose. For 200 s after
power-on the ESP32 joins your phone's hotspot: it gets the time from the
internet through your phone, and you type the times on your phone. The
ESP32 remembers them.

| Your notes | What it does |
|---|---|
| 1. WiFi on for 200 s, OLED counts 0 s → 200 s | After power-on the ESP32 joins your phone's hotspot for 200 s. The OLED shows `SETUP 36s / 200s` with a bar |
| 2. Give the times on the website | Open the address shown on the OLED in your phone's browser. Each relay has **ON-Time** `hr : min` and **OFF-Time** `hr : min` |
| 3. Done saves the times, also when the power is off, and ends the 200 s | **Done** stores the times in the ESP32's flash and switches its WiFi off |
| 4. Hour 0–23, minute 0–60 only | The page refuses anything but hour 0–23 and minute 0–59 (minute 60 is already the next hour), and the ESP32 checks again |
| 5. Time from the internet, relays switch | The time comes from the internet through your phone. Each relay turns ON at its ON-Time and OFF at its OFF-Time |
| 6. Buttons toggle the 4 relays | 4 push buttons on the board, plus an ON/OFF switch per relay on the page |
| 7. No internet → time is 12:00 | No internet time by the end of the 200 s: the clock runs as if it was 12:00 at power-on |

## Files

| File | What it is |
|---|---|
| `config.h` | **Your settings**: phone hotspot, time zone, pins |
| `myRelayController.ino` | The sketch: starts everything and keeps it running |
| `relays.h` / `relays.cpp` | The relays and their ON/OFF times (saved in flash). No need to edit |
| `buttons.h` / `buttons.cpp` | The 4 push buttons. No need to edit |
| `time_keeper.h` / `time_keeper.cpp` | Clock from the internet, 12:00 without. No need to edit |
| `setup_portal.h` / `setup_portal.cpp` | Joins the phone hotspot and runs the setup page for 200 s. No need to edit |
| `web_page.h` | The page itself. Only edit the `NAMES` line to rename the relays |
| `oled.h` / `oled.cpp` | The OLED screen. No need to edit |

## Parts

- ESP32-WROOM dev board ("ESP32 DevKit")
- 4-channel relay board, 5 V (or 4 bare relays with transistors, see below)
- SSD1306 OLED 128x64, I2C (4 pins)
- 4 push buttons
- 5 V power supply, 1 A or more
- A phone with a WiFi hotspot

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
pin can be changed in section 3 of `config.h`.

**Bare relays with transistors** (instead of a relay board), one set per relay:

- GPIO → 1 kΩ → base of an NPN transistor (2N2222, S8050 or BC337), plus 10 kΩ from base to GND
- Emitter → GND. Collector → one end of the relay coil, other end of the coil → +5 V
- Diode 1N4007 across the coil, stripe side to +5 V
- In `config.h` set `RELAY_ON_WHEN_LOW` to `false` (pin HIGH = relay ON)

If the relays switch mains voltage, keep those wires well away from the
ESP32 and unplug everything before you touch them.

## Arduino IDE

1. **Boards Manager** → install **esp32** by Espressif Systems.
2. **Library Manager** → install **Adafruit SSD1306** and click
   *Install all* (it also brings Adafruit GFX and Adafruit BusIO).
3. Open `myRelayController.ino`.
4. In `config.h` fill in `PHONE_HOTSPOT_NAME`, `PHONE_HOTSPOT_PASSWORD`
   and `TIME_ZONE`.
5. Tools → Board → **ESP32 Dev Module**, choose the port, Upload.
6. Serial Monitor at 115200 shows what it is doing.

## Your phone's hotspot

- It must use **2.4 GHz**: on an iPhone turn on **Maximize Compatibility**,
  on Android choose the **2.4 GHz** band. The ESP32 cannot see 5 GHz.
- Write the name exactly as the phone shows it, capital letters and spaces
  included. iPhone names like *Ali’s iPhone* use a special ’ that is hard to
  type: rename the phone (Settings → General → About → Name) to something
  simple like `AliPhone`.
- On an iPhone keep the Personal Hotspot screen open until the ESP32 has
  joined.
- Mobile data must be on, or the ESP32 gets no internet time.

## Using it

1. Turn on your phone's hotspot, then switch on the ESP32. (Within the
   200 s is fine too: the ESP32 keeps looking.)
2. When the ESP32 has joined, the OLED shows `Open: 192.168.43.57` (your
   number may differ). Type that address into your phone's browser.
3. Type the ON-Time and OFF-Time of each relay (24-hour clock) and press **Done**.
4. "Saved!" appears, the ESP32 leaves the hotspot and switches its WiFi
   off, and the relays follow the new times.

Without Done, the ESP32 switches its WiFi off after 200 s and the saved
times stay as they were. To change the times later, switch the ESP32 off
and on again (or press its EN/RST button): you get another 200 s, and the
page shows the saved times.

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

- As soon as the ESP32 has joined your hotspot it asks a time server on
  the internet. That takes about a second. No answer? It asks again every
  10 s.
- No internet time by the end of the setup time (no hotspot, or no mobile
  data)? Then the clock runs as if it had been **12:00** when the ESP32 was
  switched on. Until then the relays wait.
- After the setup time the WiFi is off and the ESP32 keeps the time by
  itself (about 1 second off per day). Switch it off and on with the
  hotspot on to get the exact time again.
- Internet time is UTC, so set `TIME_ZONE` in `config.h`. The page warns you
  if the ESP32 time and your phone's time are not the same.
- After a power cut the ESP32 needs the hotspot again to get the time;
  without it the clock runs from 12:00.

### OLED

| Screen | Shows |
|---|---|
| Setup, looking for the phone | `SETUP 12s / 200s`, bar, `Phone: <name>`, `Turn its hotspot on`, `Searching...` |
| Setup, on the phone | `Phone: <name>`, `Open: 192.168.43.57` (the page address), `Time: from internet` or `Time: getting...`, clock, relays 1–4 |
| Running | `Internet time` or `No internet (12:00)`, big clock, next switch (`Next: R1 ON at 08:00`), R1–R4 (white = ON) |
| Saved! | For 3 s after Done |

### Serial Monitor

```
Setup for 200 s: looking for the phone hotspot "AliPhone"
Joined the phone hotspot: open http://192.168.43.57 on your phone
Asking pool.ntp.org for the time
Internet time: 07:59:46
Setup over (Done pressed), WiFi is off
Relay 1 ON  (ON-Time)
Relay 3 ON  (button)
```

## Settings in `config.h`

| Setting | Meaning |
|---|---|
| `PHONE_HOTSPOT_NAME`, `PHONE_HOTSPOT_PASSWORD` | Your phone's hotspot (2.4 GHz). Name `""` = no WiFi at all, clock from 12:00 |
| `SETUP_SECONDS` | How long the ESP32 stays on the hotspot after power-on (200) |
| `TIME_ZONE` | Your time zone, e.g. `"IST-5:30"` for India. More examples in `config.h` |
| `RELAY_PINS`, `BUTTON_PINS` | Pins of relays 1–4 and buttons 1–4 |
| `RELAY_ON_WHEN_LOW` | `true` for most relay boards, `false` for NPN transistors or if ON and OFF are the wrong way round |
| `OLED_SDA`, `OLED_SCL`, `OLED_ADDRESS` | OLED pins and address (`0x3C`, some screens `0x3D`) |
| `NO_INTERNET_HOUR`, `NO_INTERNET_MINUTE` | Clock at power-on when there is no internet time (12:00) |

## If something is wrong

| Problem | Fix |
|---|---|
| OLED stays at `Searching...` | Hotspot on? 2.4 GHz (iPhone: Maximize Compatibility)? Name and password exactly as in `config.h`? If your phone only offers WPA3, choose WPA2/WPA3 or WPA2 |
| OLED shows `Time: getting...` and never the time | Your phone has no mobile data. Turn it on: the ESP32 asks again every 10 s |
| The page does not open | Type the exact address from the OLED, with `http://`, while the phone's hotspot is on |
| OLED stays dark | Check 3V3, GND, SDA 21, SCL 22. If Serial Monitor says `OLED not found`, try `OLED_ADDRESS 0x3D` |
| Relays are ON when the screen says OFF | Set `RELAY_ON_WHEN_LOW` to `false` |
| The time is some hours off | Set `TIME_ZONE` |
| Upload says the sketch is too big | Tools → Partition Scheme → **Huge APP** |
