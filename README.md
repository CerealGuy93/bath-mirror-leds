# Bath Mirror LEDs

![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)
![Framework](https://img.shields.io/badge/framework-Arduino-00979D)
![Home Assistant](https://img.shields.io/badge/Home%20Assistant-MQTT-41BDF5)

ESP32 firmware for an illuminated bathroom mirror with 120 LEDs, a small OLED menu, two push buttons and Home Assistant integration.

<p align="center">
  <img src="docs/brushing.gif" width="408" alt="Time lapse of the toothbrushing guide on the display"><br>
  <em>Toothbrushing guide for children, 3 minutes in time lapse</em>
</p>

## Features

- Light, toothbrushing guide and animated modes: chill, rainbow, underwater and starry sky
- Works standalone with two buttons, even without WiFi
- Home Assistant integration via MQTT discovery
- Brushing guide on the display that shows which teeth are next, with a celebration at the end
- Clock on the display while only the light is on (time from the internet)
- Smooth fading, adjustable brightness and light color
- Firmware updates over WiFi, with automatic return to the previous version if the new one does not connect
- LED strip is completely disconnected from power while the mirror is off
- Auto-off after inactivity, with a dimming warning
- Brightness, light color and auto-off time survive a power outage

## Hardware

- ESP32 DevKit (`esp32dev`)
- WS2815 LED strip, 12 V, 120 LEDs
- SSD1306 OLED display, 128x64, I2C
- 2 momentary push buttons (red and black)
- 5 V relay module (1 channel, high level trigger), switches the 12 V supply of the LED strip
- 12 V power supply
- Case: FreeCAD model in [`Case/`](Case/)

### Wiring

![Wiring diagram](docs/wiring.svg)

| ESP32 pin | Connected to |
|---|---|
| GPIO 23 | LED strip data input (DI) |
| GPIO 32 | Relay module IN |
| GPIO 21 | Display SDA |
| GPIO 22 | Display SCL |
| GPIO 4 | Red button, other side to GND |
| GPIO 15 | Black button, other side to GND |
| 3V3 | Display VCC |
| GND | Power supply, LED strip, relay module, display and buttons |

The relay switches the 12 V line of the LED strip: `COM` to the power supply, `NO` to the strip. Set its jumper to high level trigger and power it with 5 V. The step-down must be connected before the relay, so the ESP32 stays on.

The buttons use the internal pull-ups, so no external resistors are needed.

\* Suggested way to power the ESP32. **Never connect 12 V directly to the ESP32.**

## Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/)
- For Home Assistant: an MQTT broker (e.g. Mosquitto) and the MQTT integration

### Installation

1. Clone the repository:
   ```sh
   git clone https://github.com/CerealGuy93/bath-mirror-leds.git
   cd bath-mirror-leds
   ```
2. Create your configuration and fill in your WiFi and MQTT credentials and an OTA password (the file is ignored by git):
   ```sh
   cp src/config.h.example src/config.h
   ```
3. Connect the ESP32 via USB and flash it:
   ```sh
   pio run -t upload
   ```
4. Later updates can be installed over WiFi:
   ```sh
   pio run -e ota -t upload
   ```
5. Optionally, watch the serial output:
   ```sh
   pio device monitor
   ```

## Usage

| Button | Press | Double press | Long press (1.5 s) |
|---|---|---|---|
| **Red** | Start selected entry | – | Turn off |
| **Black** | Next menu entry | Next brightness level | – |

While the mirror is off, any of these gestures, including the unassigned ones, turns it on.

### Menu

Each mode has its own page with its name and an animated icon, so children can use it without reading. Black shows the next mode, red starts it. A check mark marks the running mode, and the display returns to it after 10 seconds without a button press.

The menu is in German:

| Entry | Description |
|---|---|
| Nur Licht | Light only, color adjustable in Home Assistant |
| Zähneputzen | 3 minute toothbrushing guide |
| Chilly-Modus | Slowly moving green and orange gradient |
| Regenbogen | Rainbow traveling around the mirror |
| Unterwasser | Blue and turquoise waves |
| Sternenhimmel | Twinkling stars and shooting stars |

While brushing, the display guides through the [KAI method](https://www.kindergesundheit-info.de/fileadmin/user_upload/kindergesundheit-info.de/Infografiken/Infografiken_als_PDF/Zaehneputzen-mit-Kai_BIOEG_kindergesundheit-info.pdf) in six steps of 30 seconds: chewing surfaces (lower, upper), outer surfaces (left, right as in a mirror) and inner surfaces (lower, upper). The strip fills from red to green and flashes blue when it is time for the next area. At the end there is a rainbow and a dancing tooth, then the mirror returns to light only. Pressing a button while brushing opens the menu; that first press does nothing else.

In light only mode, the display shows the time. The time zone is Central Europe, define `TIMEZONE` in `src/config.h` to change it.

### Auto-off

The mirror turns off after 10 minutes without interaction. It dims 30 seconds before; pressing a button then just extends the time, while a long press on red turns it off. Brushing is never interrupted. After a power outage the mirror stays off.

## Home Assistant

The mirror shows up automatically as a device named **Badspiegel**:

| Entity | Type | Description |
|---|---|---|
| Licht | Light | On/off, brightness and color of the `Nur Licht` mode |
| One per menu entry | Button | Starts the entry, turns the mirror on if needed |
| Modus | Sensor | Active menu entry, or `Aus` when off |
| Restzeit | Sensor | Remaining brushing time in seconds |
| Automatisch aus nach | Number | Auto-off time, 1 to 120 minutes |

See [`home-assistant/automations.example.yaml`](home-assistant/automations.example.yaml) for example automations (brightness by time of day, motion sensor).

## Project Structure

```text
├── Case/              FreeCAD model of the case
├── docs/              Wiring diagram
├── home-assistant/    Example automations
├── include/           Display menu, action queue, Home Assistant integration
├── lib/Commands/      Light modes
├── src/main.cpp       Menu entries, power, fading and settings
└── platformio.ini     Build configuration
```

To add a menu entry, extend `entries` in `src/main.cpp`. It also appears in Home Assistant automatically. Each entry needs an icon from `include/Icons.h`.

## Built With

- [FastLED](https://github.com/FastLED/FastLED)
- [U8g2](https://github.com/olikraus/u8g2)
- [ESP32_Button](https://github.com/esp-arduino-libs/ESP32_Button)
- [arduino-home-assistant](https://github.com/dawidchyrzynski/arduino-home-assistant)
