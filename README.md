# AmbiLED

ESP32-C3 SuperMini firmware for a 220-LED WS2812B (NeoPixel) strip: time-of-day colour temperature (cold mornings, no blue after sunset), animations, and a sunrise wake-up light for Brno. Controlled from a web page the board serves itself.

## Setup
1. `cp src/secrets.h.example src/secrets.h` and fill in WiFi.
2. Wiring: strip data → GPIO 1 (`LED_PIN`), 5 V PSU straight to the strip, common GND. Set `MAX_MA` in `platformio.ini` to your PSU budget (default 4000 mA); full white would draw ~13 A.
3. `pio run -e c3_mini -t upload` (USB). Later: `pio run -e c3_mini_ota -t upload` (WiFi).
4. Open <http://ambiled.local> (or the IP printed on serial).

## Behaviour
- **Auto colour**: blends two settable colours, `morning` (default #FFFEFA, ~6500 K) and `evening` (default #FF9000, warm with no blue). Pure morning 05:00–11:00, easing toward evening through the afternoon (60 % morning an hour before sunset), pure evening from sunset through the night.
- **Animations**: none, pulse (slow breathing), blobs (drifting soft spots).
- **Wake-up light** (on by default): ramps from dim orange to bright cold white over `ramp` minutes ending at today's sunrise (or a fixed time), then (default) stays on as normal light; optionally turns off `offAfterMin` minutes after the alarm. With "stay on" disabled it holds 30 min and fades out. Only runs while the strip is off; any change from the UI stops it.
- **Night off** (on by default): turns the strip off at `nightOffTime` (default 00:00).
- **Off before wake-up** (on by default, needs the alarm enabled): turns the strip off `offBeforeH` hours (default 8) before the next wake-up time. Both turn-offs fire once a day; turning the light back on afterwards sticks.
- Settings persist in NVS. Time via NTP, Europe/Prague time zone.

## API
- `GET /state` → JSON with all settings + time, sunrise, sunset, next alarm.
- `POST /set?key=value&…` → same JSON. Keys: `on` (0/1), `bri` (0–255), `auto` (0/1), `color` (hex `ff8040`), `morning` (hex), `evening` (hex), `anim` (`none|pulse|blobs`), `alarm` (0/1), `alarmAuto` (0/1, follow sunrise), `alarmTime` (`HH:MM`), `ramp` (1–120 min), `stayOn` (0/1), `offAfter` (0/1), `offAfterMin` (1–600), `nightOff` (0/1), `nightOffTime` (`HH:MM`), `offBefore` (0/1), `offBeforeH` (1–16 h). `preview=<hex>` alone shows a colour for 5 s without saving (the UI sends it while you drag a colour picker).

- `POST /update` (multipart, field `firmware`) → flashes new firmware and reboots. No auth: anyone on the LAN can use it, same as the rest of the API.

e.g. `curl -X POST "http://ambiled.local/set?on=1&bri=200&anim=blobs"`

## Test
Sun/colour logic, host compiler: `cd test && g++ -std=c++17 -I../src test_logic.cpp -o test_logic && ./test_logic`
