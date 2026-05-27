# MQTT5 Console Setup Guide

## Prerequisites
- ESP-IDF v6.0.1 installed
- ESP32-C3 board connected via USB-Serial/JTAG
- Serial terminal (PuTTY, Tera Term, minicom, etc.)

## Build & Flash
```bash
idf.py build
idf.py -p COM7 flash
idf.py -p COM7 monitor
```

## Console Commands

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

### Subscribe Topic Setup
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

## Quick Setup Example
```
wifi set MySSID MyPassword
broker set mqtt://192.168.15.1
subscribe set /topic/qos0
```

## MQTT Topics

### Publishing
Device publishes to `home/devices` on connect:
```json
{"device_id":"rctdev75a50d","ip":"192.168.13.11"}
```

### Subscribing
Subscribe to `home/sensor/<device_id>/config` and send `show` to receive:
```json
{"device_id":"rctdev75a50d","ip":"192.168.13.11","led0":false,"led1":true}
```

## NVS Storage
All settings are saved to NVS flash and persist across reboots.
