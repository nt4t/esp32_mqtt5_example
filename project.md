# MQTT5 ESP-IDF Project Summary

## Overview
ESP-IDF MQTT v5 sample application demonstrating the ESP-MQTT library with MQTT protocol version 5.

## Target Hardware
- **Chip:** ESP32-C3 (Rev v0.3)
- **Flash:** 2MB, DIO, 80MHz
- **Interface:** USB-Serial/JTAG (COM7)

## Project Structure
```
mqtt5/
├── CMakeLists.txt          # Top-level build config
├── README.md               # Documentation
├── sdkconfig               # Generated build config
├── sdkconfig.defaults      # Default config overrides
 ├── main/
  │   ├── app_main.c          # Main application (785 lines)
│   ├── CMakeLists.txt
│   ├── Kconfig.projbuild   # Broker URL config
│   └── idf_component.yml   # Dependencies
├── build/                  # Build output
└── managed_components/     # Managed dependencies
```

## Key Features Implemented
- MQTT v5 protocol with session management
- Publish/subscribe/unsubscribe with QoS 0 and QoS 1
- Shared subscriptions (`$share/group1/`)
- User properties on connect, publish, subscribe, unsubscribe
- Publish properties: payload format indicator, response topic, correlation data
- Last will message with user properties
- Full event loop: CONNECT, ERROR, SUBSCRIBED, UNSUBSCRIBED, PUBLISHED, DATA, DISCONNECTED
- Auto-reconnect every 60s on transport error
- IP address retrieval via DHCP event
- Device unique ID generation (rctdev prefix + MAC suffix)
- Publishes device info (device_id, ip) to `home/devices` on MQTT connect
- Subscribes to `home/sensor/[device_id]/config` for remote configuration
- Responds to `show` command on config topic with device info and LED status
- Console commands: `wifi`, `broker`, `subscribe`, `led0`, `led1`
- NVS storage for WiFi credentials, broker URL, and subscribe topic

## Dependencies
- `espressif/mqtt` (1.0.0)
- `espressif/ethernet_init` (1.2.0)
- `protocol_examples_common` (WiFi/Ethernet setup)
- IDF v6.0.1

## MQTT Topics
- **Publish:** `home/devices` - Device info JSON on connect (`{"device_id":"rctdev75a50d","ip":"192.168.13.11"}`)
- **Subscribe:** `home/sensor/[device_id]/config` - Remote config requests
- **Response:** Publishes to request topic on `show` command (`{"device_id":"rctdev75a50d","ip":"192.168.13.11","led0":false,"led1":true}`)
- **Subscribe:** Configurable via console (`subscribe set <topic>`)

## Configuration
- **Broker URL:** `mqtt://192.168.15.1` (default: `mqtt://mqtt.eclipseprojects.io`)
- **WiFi SSID:** `..`
- **WiFi Password:** ``
- **MQTT Credentials:** username `123`, password `456`
- **Subscribe Topic:** configurable via console (`subscribe set <topic>`)
- **Protocol:** MQTT v5
- **Reconnect:** 60s timeout on transport error

## Console Commands
- `wifi set <ssid> [password]` - Set WiFi credentials (stored in NVS)
- `wifi show` - Show stored WiFi credentials
- `wifi clear` - Clear stored WiFi credentials
- `broker set <url>` - Set MQTT broker URL (stored in NVS)
- `broker show` - Show stored broker URL
- `broker clear` - Clear stored broker URL
- `subscribe set <topic>` - Set MQTT subscribe topic (stored in NVS)
- `subscribe show` - Show stored subscribe topic
- `subscribe clear` - Clear stored subscribe topic
- `led0 <on|off|toggle>` - Control LED0 (GPIO12)
- `led1 <on|off|toggle>` - Control LED1 (GPIO13)

## Build & Flash
```bash
idf.py build
idf.py -p COM7 flash
```

## Output
- Bootloader: 0x0 (21,072 bytes)
- Partition table: 0x8000 (3,072 bytes)
- App: 0x10000 (966,384 bytes)

## Status
- ✅ Project built successfully
- ✅ Flash completed to ESP32-C3 on COM7
- ✅ Device hard-reset and running
