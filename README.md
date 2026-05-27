# ESP32 MQTT5 Example

ESP-IDF MQTT v5 sample application for ESP32-C3 demonstrating smart home device communication with MQTT protocol version 5.

## Target Hardware
- **Chip:** ESP32-C3 (Rev v0.3)
- **Flash:** 2MB, DIO, 80MHz
- **Interface:** USB-Serial/JTAG

## Key Features
- MQTT v5 protocol with auto-reconnect (60s timeout)
- Device unique ID generation (rctdev prefix + MAC suffix)
- Publishes device info on connect to `home/devices` topic
- Remote configuration via `home/sensor/[device_id]/config` topic
- LED control via MQTT messages
- Console commands for WiFi, broker, and subscribe topic configuration
- NVS flash storage for persistent settings

## MQTT Topics

### Publishing
Device publishes JSON on MQTT connect:
```json
{"device_id":"rctdev75a50d","ip":"192.168.13.11"}
```
Topic: `home/devices`

### Subscribing (Remote Config)
Send `show` to subscribe to receive device info and LED status:
```json
{"device_id":"rctdev75a50d","ip":"192.168.13.11","led0":false,"led1":true}
```
Topic: `home/sensor/<device_id>/config`

### LED Control
Send `led0_toggle` or `led1_toggle` to configurable subscribe topic.

## Console Commands

Connect via serial terminal (115200 baud) and use:

### WiFi Setup
```
wifi set <ssid> <password>    # Set WiFi credentials
wifi password <password>      # Update password only
wifi show                     # Show stored credentials
wifi clear                    # Clear stored credentials
```

### Broker Setup
```
broker set <url>              # Set MQTT broker URL (e.g., mqtt://192.168.15.1)
broker show                   # Show stored broker URL
broker clear                  # Clear stored broker URL
```

### Subscribe Topic
```
subscribe set <topic>         # Set MQTT subscribe topic
subscribe show                # Show stored subscribe topic
subscribe clear               # Clear stored subscribe topic
```

### LED Control
```
led0 on|off|toggle            # Control LED0 (GPIO12)
led1 on|off|toggle            # Control LED1 (GPIO13)
```

## Quick Setup
```
wifi set MySSID MyPassword
broker set mqtt://192.168.15.1
subscribe set /topic/qos0
```

## Build & Flash
```bash
idf.py build
idf.py -p PORT flash
idf.py -p PORT monitor
```

## Configuration
- **Broker URL:** `mqtt://192.168.15.1` (configurable via console)
- **MQTT Credentials:** username `123`, password `456`
- **Protocol:** MQTT v5
- **Reconnect:** 60s timeout on transport error

## Dependencies
- `espressif/mqtt` (1.0.0)
- ESP-IDF v6.0.1

## Project Structure
```
mqtt5/
├── CMakeLists.txt
├── README.md
├── sdkconfig
├── sdkconfig.defaults
├── main/
│   ├── app_main.c
│   ├── app_console.c
│   ├── app_console.h
│   ├── CMakeLists.txt
│   └── Kconfig.projbuild
└── build/
```
