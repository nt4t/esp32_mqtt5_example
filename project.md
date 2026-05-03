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
│   ├── app_main.c          # Main application (290 lines)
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
- WiFi connectivity with configurable broker URL

## Dependencies
- `espressif/mqtt` (1.0.0)
- `espressif/ethernet_init` (1.2.0)
- `protocol_examples_common` (WiFi/Ethernet setup)
- IDF v6.0.1

## Configuration
- **Broker URL:** `mqtt://192.168.15.1` (default: `mqtt://mqtt.eclipseprojects.io`)
- **WiFi SSID:** `..`
- **WiFi Password:** `Fighter256256`
- **MQTT Credentials:** username `123`, password `456`
- **Protocol:** MQTT v5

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
