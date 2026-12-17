# AmbiLED

Firmware for an ESP32-C3 driving a WS2812B / NeoPixel LED strip as room lighting:

- **Follows the time of day**: cold light in the morning, warm light with no blue after sunset. Sunrise and sunset are calculated on the device for your location.
- **Sunrise wake-up light**: fades in from dim orange to bright cold white, timed to sunrise or to a fixed time.
- **Brightness, fixed colours and gentle animations** (pulse, drifting blobs).
- **Automatic turn-off** at night, a set number of hours before wake-up, or after waking.
- **Web UI and JSON API** served by the board itself at `http://ambiled.local`. No cloud, no app, no account.
- **Updates over WiFi** after the first USB flash.

Built and tested on an ESP32-C3 SuperMini with a 220-LED strip. Other ESP32-C3 boards should work with a different pin.

## Hardware

- An ESP32-C3 board, e.g. ESP32-C3 SuperMini.
- A WS2812B (GRB, 800 kHz) LED strip.
- A 5 V power supply sized for the strip. At full white each LED draws about 60 mA, so 220 LEDs can draw about 13 A.

Wiring:
- Strip data → `LED_PIN` (GPIO 1 by default). A 300–500 Ω series resistor on the data line is recommended.
- Feed the strip's 5 V straight from the power supply, not through the board. For long strips, feed power at both ends.
- Connect the board's GND to the strip's GND.

The firmware limits the total current to `MAX_MA` by scaling brightness down, so a smaller supply is fine. Set `MAX_MA` to your supply's rating, minus some headroom.

## Setup

Requires [PlatformIO](https://platformio.org/).

1. Copy `src/secrets.h.example` to `src/secrets.h` and enter your WiFi name and password. This file is git-ignored.
2. Edit the `build_flags` in `platformio.ini`:

   | Flag | Meaning | Default |
   |------|---------|---------|
   | `LED_PIN` | GPIO for the strip's data line | `1` |
   | `NUM_LEDS` | number of LEDs | `220` |
   | `MAX_MA` | current budget for the strip, mA | `4000` |
   | `LATITUDE`, `LONGITUDE` | your location, for sunrise/sunset | Brno, CZ |
   | `TZ_INFO` | POSIX time zone string ([list](https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv)) | `Europe/Prague` |

3. Connect the board over USB and flash it:
   ```
   pio run -e c3_mini -t upload
   ```
4. Open `http://ambiled.local`, or the IP address printed on the serial monitor (`pio device monitor`).

Later updates can go over WiFi:
```
pio run -e c3_mini_ota -t upload
```

If the board won't join WiFi: some ESP32-C3 SuperMini boards have a weak antenna design and only connect at reduced transmit power. The firmware already uses 8.5 dBm; see `WiFi.setTxPower` in `src/main.cpp`.

## How it works

**Auto colour.** Blends two colours you choose in the UI:
- *Morning* (default `#FFFEFA`, about 6500 K): used alone from 05:00 to 11:00.
- *Through the afternoon*: eases toward the evening colour, reaching 60 % morning an hour before sunset.
- *Evening* (default `#FF9000`, warm, with no blue): used alone from sunset through the night.

Dragging a colour picker in the UI shows that colour on the strip for 5 s, even when the strip is off.

**Fixed colour.** Turn auto colour off to use a single colour.

**Animations.** None, pulse (slow breathing), or blobs (soft spots drifting along the strip).

**Wake-up light** (on by default):
- Over `ramp` minutes (default 30), fades from dim orange to bright cold white, reaching full brightness at today's sunrise, or at a fixed time if you set one.
- *Stay on afterwards* (on by default): the light then carries on as normal lighting. With this off, it holds for 30 minutes and fades out.
- *Then turn off* (off by default): switches the light off a set number of minutes after the wake-up time.
- It only starts while the strip is off. Any change in the UI stops a running wake-up.

**Automatic turn-off.** Each fires once a day. If you turn the light back on afterwards, it stays on.
- *Night off* (on by default): at a fixed time, default 00:00.
- *Off before wake-up* (on by default, needs the wake-up light enabled): a set number of hours before the next wake-up, default 8.

**Saved settings.** All settings are saved on the board and survive reboots and firmware updates. Time comes from NTP (`pool.ntp.org`). Until the first sync, the alarm and timers don't run and auto colour uses its noon colour.

## API

All endpoints are plain HTTP on port 80.

- `GET /` → the web UI.
- `GET /state` → JSON with all settings, plus current time, sunrise, sunset, next wake-up and whether a wake-up is running.
- `POST /set?key=value&...` → changes any settings, saves them, and returns the same JSON as `/state`.
- `POST /set?preview=<hex>` → shows a colour for 5 s without saving.
- `POST /update` → flashes new firmware and reboots. Multipart upload, field `firmware`.

`/set` keys:

| Key | Values | |
|-----|--------|--|
| `on` | 0/1 | light on/off |
| `bri` | 0–255 | brightness |
| `auto` | 0/1 | auto colour by time of day |
| `color` | hex, e.g. `ff8040` | fixed colour |
| `morning`, `evening` | hex | auto colour endpoints |
| `anim` | `none`, `pulse`, `blobs` | animation |
| `alarm` | 0/1 | wake-up light enabled |
| `alarmAuto` | 0/1 | wake up at sunrise instead of `alarmTime` |
| `alarmTime` | `HH:MM` | fixed wake-up time |
| `ramp` | 1–120 | wake-up fade-in, minutes |
| `stayOn` | 0/1 | stay on after wake-up |
| `offAfter`, `offAfterMin` | 0/1, 1–600 | turn off N minutes after wake-up |
| `nightOff`, `nightOffTime` | 0/1, `HH:MM` | turn off at a fixed time |
| `offBefore`, `offBeforeH` | 0/1, 1–16 | turn off N hours before wake-up |

Example:
```
curl -X POST "http://ambiled.local/set?on=1&bri=200&anim=blobs"
```

**Security:** there is no authentication. Anyone on your local network can control the light and upload firmware. Don't expose the board to the internet.

## Tests

The sunrise and colour logic has a small host-side test:
```
cd test
g++ -std=c++17 -I../src test_logic.cpp -o test_logic && ./test_logic
```
