# Course: write the Relay Controller yourself

A course outline for writing this project yourself, one module per part of
the project. Do the modules in order. Each one ends with a small sketch you
write and test yourself. The finished project in this folder is your answer
key: write your own version first, and look at it only when yours works or
you're really stuck.

| Modules | After them you can write |
|---|---|
| 0–1 | Basic sketches and the C++ you need |
| 2–6 | `relays.cpp`, `buttons.cpp` |
| 7 | `oled.cpp` |
| 8–9 | `time_keeper.cpp` |
| 10–11 | `web_page.h`, `setup_portal.cpp` |
| 12–13 | `myRelayController.ino`, `config.h`, testing |

## Your progress

When you finish a module, change its `[ ]` to `[x]`.

- [ ] Module 0: Tools
- [ ] Module 1: The C++ you need
- [ ] Module 2: Relays (outputs)
- [ ] Module 3: Timing without `delay()`
- [ ] Module 4: Buttons
- [ ] Module 5: Remembering data in flash
- [ ] Module 6: Timer logic (pure thinking, no new hardware)
- [ ] Module 7: The OLED
- [ ] Module 8: WiFi: joining the phone's hotspot
- [ ] Module 9: Internet time
- [ ] Module 10: The web page (HTML, CSS, JavaScript)
- [ ] Module 11: The web server on the ESP32
- [ ] Module 12: Putting it together
- [ ] Module 13: Testing and debugging on your own
- [ ] Final exercise

## Module 0: Tools

- Install Arduino IDE and the **esp32** board package; choose the board and port; upload.
- `setup()` runs once, `loop()` runs forever.
- `Serial.begin(115200)`, `Serial.println()`, `Serial.printf()`, Serial Monitor.
- **Build:** blink the on-board LED and print a counter every second.

## Module 1: The C++ you need

- Types: `int`, `bool`, `uint8_t`, `unsigned long`; `const` and `#define`.
- `if`, `for`, functions, return values, reference parameters (`int& hour`).
- Arrays, `struct`, `enum`.
- Text: `char` arrays, `snprintf`, `String`.
- Several files: `.h` declares, `.cpp` contains the code, `#include`, `#pragma once`, `static` keeps things private to one file.
- **Build:** a function `minutesOf(h, m)` and an array of 4 structs printed on Serial, then moved into a `.h`/`.cpp` pair.

## Module 2: Relays (outputs)

- How a relay works (coil, COM/NO/NC); relay boards that switch ON when their input is LOW.
- Transistor driver: NPN, base resistor, pull-down resistor, flyback diode, and why a 3.3 V pin can't drive a coil directly.
- `pinMode`, `digitalWrite`. Set the OFF level before the pin becomes an output, so the relays don't click at boot.
- Which ESP32 pins are safe to use (look up "strapping pins").
- **Build:** a function `setRelay(n, on)` that remembers each state in `bool isOn[4]` and prints a line only when something changes.

## Module 3: Timing without `delay()`

- Why `delay()` freezes everything else (buttons, screen, web page).
- The `if (millis() - last >= interval)` pattern, and why it still works when `millis()` wraps around.
- Every part of the program gets a `begin()` (called once) and a `loop()` (called all the time).
- **Build:** 2 LEDs blinking at different speeds, plus a Serial message every 5 s, all at the same time.

## Module 4: Buttons

- `INPUT_PULLUP`: wire the button to GND, LOW means pressed.
- Contact bounce and debouncing (the button must read the same for 40 ms).
- React to the press itself, not to holding the button down.
- **Build:** each button toggles its relay. Count presses on Serial to prove that one press gives exactly one toggle.

## Module 5: Remembering data in flash

- `Preferences`: `begin`, `putBytes`/`getBytes`, `isKey`, `end`; storage areas and keys.
- Check what you read back (size and ranges), and use defaults on the very first start.
- Write only when something changes, because flash wears out.
- **Build:** a boot counter that survives power-off, then save and load `RelayTimes times[4]`.
- **Examples:** File → Examples → Preferences → *StartCounter*, *Prefs2Struct*.

## Module 6: Timer logic (pure thinking, no new hardware)

- Minute of the day: `h * 60 + m`. Three cases: ON < OFF, ON > OFF (over midnight), ON == OFF (no timer).
- Switch only when the timer's answer changes. That's why a button press lasts until the next ON or OFF time.
- When the clock first becomes known, put every relay into the state its times call for.
- "Next switch": the soonest event over all relays, using `% 1440`.
- **Build:** test `timerWantsOn()` on Serial against a table of cases: 07:59, 08:00, 17:59 and 18:00 for 08:00–18:00; 23:00, 05:59 and 06:00 for 22:00–06:00. Then make a fake clock that runs 1 minute per second and watch the relays switch.

## Module 7: The OLED

- I2C: SDA/SCL pins and addresses. Find your screen with File → Examples → Wire → *WireScan*.
- Adafruit SSD1306 and GFX: `begin`, `clearDisplay`, `setCursor`, `setTextSize`, `print`, `drawRect`, `fillRect`, `drawRoundRect`, `display`.
- Screen math: 128×64 pixels, each letter is 6×8, which gives you centering and right-aligning.
- Redraw every 200 ms, not every loop. Choose which screen to draw from the program's state.
- **Build:** a counter, then a progress bar from 0 to 200 s, then 4 relay boxes (filled = ON).
- **Example:** Adafruit SSD1306 → *ssd1306_128x64_i2c*.

## Module 8: WiFi: joining the phone's hotspot

- `WiFi.begin(name, password)`, `WiFi.status() == WL_CONNECTED`, `WiFi.localIP()`, `WiFi.disconnect(true)`.
- Never wait in a `while` loop: check the status inside `loop()`.
- Automatic reconnect, 2.4 GHz only, `WiFi.persistent(false)`.
- **Build:** join your hotspot, show the IP on the OLED, and print "joined" or "lost" when you switch the hotspot off and on.
- **Examples:** WiFi → *WiFiClientConnect*, *WiFiClientEvents*.

## Module 9: Internet time

- `configTzTime(TZ, server1, server2)`, plus a callback that tells you when the time has arrived.
- Reading the time: `time()`, `localtime_r`, `struct tm`. Time zone strings such as `"IST-5:30"`.
- Setting the time yourself: `mktime` + `settimeofday`. That's the 12:00 fallback, plus the seconds since power-on.
- Ask again every 10 s until a time server answers.
- **Build:** print the local time every second, then turn off mobile data and make the 12:00 fallback work.
- **Example:** ESP32 → Time → *SimpleTime*.

## Module 10: The web page (HTML, CSS, JavaScript)

- HTML: `form`, `input type="number"`, `button`.
- CSS for phones: the viewport meta tag, flex/grid, cards.
- JavaScript: `getElementById`, `addEventListener`, `fetch()` with GET and POST, `URLSearchParams`, JSON, `setInterval`/`setTimeout`, number checks with a regex such as `/^\d{1,2}$/`.
- Build the page on your PC first: open the `.html` file in a browser and use fake data.
- Then put it into the sketch as a raw string: `R"rawpage( ... )rawpage"` with `PROGMEM`.
- **Build:** the 4 relay cards, the error messages, and a Done button that shows what it would send.

## Module 11: The web server on the ESP32

- `WebServer server(80)`, `server.on(path, method, function)`, `server.send(code, type, text)`, `send_P`, `server.arg()`, `onNotFound`, `handleClient()`, `server.stop()`.
- HTTP basics: GET vs POST, status codes 200, 400 and 302, building JSON by hand.
- Never trust the browser: check every number again on the ESP32.
- **Build, in 3 steps:**
  1. A page with one button that toggles the on-board LED.
  2. A `/state` page that returns JSON you can open in the browser.
  3. A `/save` that checks the numbers and stores the times.
- **Examples:** WebServer → *HelloServer*, *AdvancedWebServer*.

## Module 12: Putting it together

- Draw the flow on paper first: power-on → looking for the hotspot → on the hotspot (page open) → setup over (WiFi off) → running.
- The setup window: 200 s timed with `millis()`, or 1.5 s after Done (so the "Saved!" answer still reaches the phone). Then the server and WiFi go off.
- Split the jobs: setup page and WiFi, clock, relays, buttons, OLED. Decide the order of the calls in `setup()` and `loop()`.
- Put every name and pin in one `config.h`.
- **Build:** `myRelayController.ino` that calls each part's `begin()` and `loop()`.

## Module 13: Testing and debugging on your own

- Write a test table (situation → what should happen):
  - hotspot on or off
  - mobile data on or off
  - Done pressed early
  - setup time running out
  - a power cut
  - a button pressed during setup
- Speed up testing: set `SETUP_SECONDS` to 20 and use a fast fake clock.
- Fix compile errors starting from the first one. Add Serial messages to see what the code is doing.
- Hardware suspects:
  - the screen not found: use the I2C scanner
  - the ESP32 restarting when a relay clicks: the power supply is too weak
  - the hotspot not found: it's on 5 GHz
- Commit with git after every step that works, so you can always go back.

## Final exercise

Start from an empty sketch and rebuild the whole project from your notes 1–7
(listed at the top of `README.md`), one module at a time, without looking.
Compare with the answer key only once each module works.

## Where to look things up

- Arduino Reference (arduino.cc)
- Espressif's Arduino-ESP32 documentation
- Adafruit's GFX guide (learn.adafruit.com)
- MDN Web Docs for HTML, CSS and JavaScript
- The example sketches named above, in Arduino IDE under File → Examples
