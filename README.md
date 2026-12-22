# ESP32 Smart Home

A small smart home system built on the ESP32. The board creates its own Wi-Fi hotspot and hosts a web dashboard where you can switch an LED and a fan, and watch the room's temperature and humidity. No router or internet connection is needed.

## Table of Contents

- [Features](#features)
- [Project Photos](#project-photos)
- [How It Works](#how-it-works)
- [Components](#components)
- [Wiring](#wiring)
- [Software Setup](#software-setup)
- [Usage](#usage)
- [Web API](#web-api)
- [Code Overview](#code-overview)
- [Configuration](#configuration)
- [Troubleshooting](#troubleshooting)
- [Limitations](#limitations)
- [Future Improvements](#future-improvements)
- [Safety](#safety)

## Features

- Wi-Fi access point mode, so it works offline
- Mobile-friendly web dashboard
- ON/OFF control of an LED and a fan through relays
- Temperature and humidity from a DHT11 sensor
- 128x64 OLED showing readings and device status
- Dashboard refreshes every 2 seconds
- Relays are set to OFF at startup

## Project Photos

### Working Prototype

| Full setup | LED control | Dashboard and OLED |
|---|---|---|
| ![Full setup](images/full-setup.jpg) | ![LED switched on from the phone](images/led-control.jpg) | ![Phone dashboard, fan and OLED](images/dashboard-oled.jpg) |

### Auto Mode Version

These photos show a version with automatic fan control and adjustable temperature limits. The code for that mode is not part of `ESP32_Smart_Home.ino`.

**Hardware**

![ESP32, relay module and OLED in auto mode](images/auto-hardware.jpg)

**Web dashboard**

![Dashboard with auto fan settings](images/auto-dashboard.jpg)

**OLED display**

![OLED showing auto mode](images/auto-oled.jpg)

## How It Works

```
Phone / Laptop  <-- Wi-Fi -->  ESP32  -->  Relays  -->  LED, Fan
                                 |
                                 +<-- DHT11 sensor
                                 +--> OLED display
```

1. The ESP32 starts a hotspot and a web server on port 80.
2. You connect and open the dashboard.
3. Button presses send requests that switch the relays.
4. The sensor is read every 2 seconds, and the OLED is updated.
5. The page fetches the latest status every 2 seconds.

## Components

| Component | Quantity |
|---|---|
| ESP32 development board | 1 |
| DHT11 temperature and humidity sensor | 1 |
| SSD1306 OLED, 128x64, I2C (address 0x3C) | 1 |
| Relay module, active LOW | 2 channels |
| LED or lamp | 1 |
| Fan | 1 |
| Jumper wires and suitable power supply | As needed |

## Wiring

| Module pin | ESP32 pin |
|---|---|
| LED relay IN | GPIO 23 |
| Fan relay IN | GPIO 25 |
| DHT11 DATA | GPIO 18 |
| OLED SDA | GPIO 21 |
| OLED SCL | GPIO 22 |

Connect VCC and GND of each module according to its rated voltage, and keep a common ground between the ESP32 and the modules. Power the fan from a supply that matches its rating, not from an ESP32 pin.

## Software Setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Install the ESP32 board package from **Boards Manager** (search `esp32`).
3. Install these from **Library Manager**:
   - DHT sensor library for ESPx
   - Adafruit GFX Library
   - Adafruit SSD1306
4. Open `ESP32_Smart_Home.ino`.
5. Select your ESP32 board and port.
6. Click **Upload**.

## Usage

1. Power on the ESP32.
2. Connect your phone or laptop to the Wi-Fi network:
   - **SSID:** `ECE_SmartHome`
   - **Password:** `12345678`
3. Open `http://192.168.4.1` in a browser. The Serial Monitor (115200 baud) also prints the address.
4. Use the buttons to control the LED and fan.

If your phone warns that the network has no internet, choose to stay connected.

## Web API

| Endpoint | Description |
|---|---|
| `/` | Dashboard page |
| `/control?device=led&state=on` | Turn LED on |
| `/control?device=led&state=off` | Turn LED off |
| `/control?device=fan&state=on` | Turn fan on |
| `/control?device=fan&state=off` | Turn fan off |
| `/status` | Current status as JSON |

Example `/status` response:

```json
{"led":"ON","fan":"OFF","temp":"28.0","humidity":"64.0"}
```

An invalid device or state returns HTTP 400.

## Code Overview

| Function | Purpose |
|---|---|
| `setRelay()` | Drives an active LOW relay |
| `updateOLED()` | Redraws the display |
| `handleRoot()` | Serves the dashboard |
| `handleControl()` | Processes ON/OFF requests |
| `handleStatus()` | Returns status as JSON |
| `setup()` | Initialises pins, sensor, OLED, Wi-Fi and server |
| `loop()` | Handles clients and reads the sensor |

## Configuration

- **Wi-Fi name and password:** edit `ssid` and `password`. The password needs at least 8 characters.
- **Pins:** edit the `#define` lines.
- **Active HIGH relay:** reverse `LOW` and `HIGH` in `setRelay()`, and change the two initial `digitalWrite()` calls in `setup()` to `LOW`.
- **DHT22 sensor:** change `DHTesp::DHT11` to `DHTesp::DHT22`.

## Troubleshooting

| Problem | What to check |
|---|---|
| OLED is blank | SDA/SCL wiring and I2C address |
| Readings stay at 0.0 | DHT11 wiring and power |
| Readings never change | Sensor may have disconnected, since the last good value is kept |
| Relays work in reverse | Your module may be active HIGH |
| Page does not load | Confirm you are on the ESP32 hotspot; turn off mobile data |
| Upload fails | Check board and port; hold BOOT while uploading |

## Limitations

- No login on the dashboard: anyone on the hotspot can control the devices.
- Traffic uses plain HTTP.
- Control works only within the hotspot's range.
- Device states reset to OFF after a restart.

## Future Improvements

- Merge the auto mode version into this code
- Dashboard login
- Connect to a home router for wider access
- Sensor error messages
- Data logging and graphs

## Safety

Relays may be used to switch mains voltage, which can cause serious injury or fire. Test with low-voltage loads first, and have mains wiring done by a qualified person.
