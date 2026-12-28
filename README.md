# Smart Energy Meter

A robust Arduino-based smart energy meter that reads P1 port data from smart electricity meters and publishes real-time energy consumption data via MQTT.

## Features

- **P1 Smart Meter Integration**: Reads OBIS protocol data from European smart meters via P1 port
- **Real-time Energy Monitoring**: Tracks electricity consumption, production, voltage, and current across multiple phases
- **MQTT Publishing**: Publishes structured data to MQTT broker for integration with home automation systems
- **WiFi Connectivity**: Non-blocking WiFi connection with automatic reconnection
- **Robust Error Handling**: Gracefully handles connection failures and continues operation
- **Comprehensive Data Parsing**: Extracts 25+ different energy measurements including:
  - Total energy usage and production (kWh)
  - Current power usage and production (kW)
  - Reactive energy measurements (kVAr)
  - Per-phase voltage, current, and power measurements
  - System timestamps

## Hardware Requirements

- **Arduino Nano 33 IoT** (ATmega4809 + WiFi module)
- **P1 Cable** for connecting to smart meter
- **Smart Meter** with P1 port (standard in Netherlands, Sweden, and other European countries)

### Custom P1 Adapter Board

This project includes a custom PCB design for interfacing the Arduino Nano 33 IoT with P1 smart meters. Originally designed for a Raspberry Pi Zero, the design was adapted for Arduino Nano 33 IoT due to significantly lower power consumption requirements.

- **KiCad Schematic**: [hanp1-rpi-zero-w.kicad_sch](assets/hanp1-rpi-zero-w.kicad_sch)
- **KiCad PCB Layout**: [hanp1-rpi-zero-w.kicad_pcb](assets/hanp1-rpi-zero-w.kicad_pcb)

The adapter board provides proper signal conditioning and isolation for safe connection between the P1 port and Arduino.

#### Schematic Diagram

![P1 Adapter Schematic](assets/pi-adapter-schematic.png)

### Smart Meter Compatibility

⚠️ **Important**: Before starting this project, verify that your smart meter has a P1 port and supports the OBIS protocol. Check your meter's documentation or contact your energy provider to confirm P1 compliance. Not all smart meters include P1 ports, and specifications may vary by country and manufacturer.

## Dependencies

This project uses PlatformIO and includes the following libraries:

```ini
arduino-libraries/WiFiNINA@^1.8.14
knolleary/PubSubClient@^2.8
arduino-libraries/Arduino_LSM6DS3@^1.0.3
adafruit/DHT sensor library@^1.4.6
adafruit/Adafruit Unified Sensor@^1.1.14
```

## Installation

1. **Clone the repository**:
   ```bash
   git clone <repository-url>
   cd energy-meter
   ```

2. **Configure secrets**: Copy and edit the secrets template:
   ```bash
   cp lib/ArduinoSecrets/arduino_secrets.h.template lib/ArduinoSecrets/arduino_secrets.h
   ```

3. **Edit configuration**: Update `arduino_secrets.h` with your settings:
   ```cpp
   #define SECRET_SSID "your-wifi-ssid"
   #define SECRET_PASS "your-wifi-password"
   #define SECRET_MQTT_SERVER "your-mqtt-broker-ip"
   #define SECRET_MQTT_USERNAME "your-mqtt-username"
   #define SECRET_MQTT_PASSWORD "your-mqtt-password"
   ```

4. **Build and upload**:
   ```bash
   pio run -t upload
   ```

5. **Monitor output**:
   ```bash
   pio device monitor
   ```

## Configuration

### Hardware Setup

1. **Build the P1 adapter board** using the provided KiCad files (recommended) or connect P1 cable directly
2. **Connect P1 cable** to your smart meter's P1 port
3. **Connect the adapter board** to Arduino Nano 33 IoT Serial1 pins
4. **Power the Arduino** via USB or external supply

### MQTT Topics

The device publishes data to the following MQTT topics:

| Topic | Description | Unit |
|-------|-------------|------|
| `timestamp` | Smart meter timestamp | |
| `total_energy_usage` | Total energy consumed | kWh |
| `total_energy_returned` | Total energy produced | kWh |
| `current_power_usage` | Current power consumption | kW |
| `current_power_returned` | Current power production | kW |
| `voltage_phase1/2/3` | Voltage per phase | V |
| `current_phase1/2/3` | Current per phase | A |
| `status` | WiFi and MQTT state, e.g. `WiFi:OK MQTT:OK` | |
| `uptime` | Device uptime | seconds |
| `rssi` | WiFi signal strength | dBm |
| `bssid` | MAC address of the access point the board is joined to | |
| `wifi_strongest_ap_scan` | 1 when the board picks the strongest access point, 0 when it joins the first one it finds (NINA firmware older than 3.0.2) | |
| `wifi_reconnects` | WiFi (re)connects since boot | count |
| `mqtt_reconnects` | MQTT (re)connects since boot | count |
| `reset_cause` | Why the board last rebooted (SAMD21 `PM->RCAUSE`): 1 power-on, 4 brownout, 16 reset pin, 32 watchdog, 64 offline reboot | |

### Serial Communication

- **P1 Port**: 115200 baud (Serial1)
- **Debug Console**: 9600 baud (Serial)

## Architecture

### Core Components

- **Main Loop** (`src/main.cpp`): Non-blocking main application logic
- **OBIS Parser** (`lib/ObisParser/`): Parses P1 protocol data
- **MQTT Helper** (`lib/MqttHelper/`): Handles MQTT connections and publishing
- **WiFi Setup** (`lib/WiFiSetup/`): WiFi connection management
- **System Info** (`lib/SystemInfo/`): Device status reporting

### Data Flow

1. Arduino reads P1 data via Serial1 at 115200 baud
2. OBIS Parser extracts structured data from raw P1 telegram
3. MQTT Helper publishes parsed data to configured MQTT broker
4. Home automation systems can subscribe to MQTT topics

## Monitoring

### Status Indicators

- **WiFi/MQTT**: Reconnect attempted every 5 seconds; each WiFi reconnect power-cycles the NINA module (`WiFi.end()` before `WiFi.begin()`)
- **Heartbeat**: `status`, `uptime`, `rssi`, reconnect counters and `reset_cause` published every 30 seconds
- **Watchdog**: A 16 s hardware watchdog reboots the board if the main loop stalls. An MQTT connection attempt can block longer than that, so it gets up to 30 s extra
- **Offline reboot**: The board reboots if no heartbeat has reached the broker for 10 minutes. The check runs on every watchdog feed (`lib/OfflineGuard/`), so call `feedWatchdog()`, never `Watchdog.reset()` directly
- **P1 Data**: Real-time parsing and publishing

### Access point choice

With several access points on the same SSID, the NINA module by default joins the first one it hears, even when another is much stronger. On each (re)connect the sketch asks the module to scan every channel and join the access point with the strongest signal instead. This needs NINA firmware 3.0.2 or later; update it with the Arduino IDE (Tools → WiFi101 / WiFiNINA Firmware Updater) or `arduino-fwuploader`. With older firmware the board logs a warning and connects as before. Check `bssid` and `rssi` to see which access point it picked.

### Power

The WiFi radio draws current bursts when it starts and transmits. A weak supply makes the 3.3 V rail sag, and the board resets with `reset_cause` 4 (brownout) or the WiFi drops out while the board keeps running. Use a short, good USB cable on the bench. On the P1 port, which is typically specified for about 250 mA, put a 470–1000 µF capacitor across 5 V/GND on the adapter board.

### Debugging

Enable verbose output in `platformio.ini`:
```ini
build_flags = -DDEBUG_MODE
```

## Maintenance

### Replacing or updating a board

- Keep only one board online at a time. All boards use the MQTT client ID `ArduinoClient`, so two would keep disconnecting each other.
- Back up the current firmware before flashing a board that works. Double-tap reset to enter the bootloader, then run `bossac --port <port> -U true --read backup.bin`. Restore it with `bossac --port <port> --erase --write --verify --reset -U true backup.bin`. The backup contains your WiFi and MQTT passwords, so don't commit or share it.
- The bootloader does not report the board's USB serial number. With several boards around, connect only the one you want to flash.
- Updating the NINA firmware overwrites the sketch. Flash the sketch again afterwards.

### Testing the offline reboot

1. Note `reset_cause` and `uptime`.
2. Block the board's access to the broker on the router, including the open connection, for at least 12 minutes. Then remove the block.
3. The board should reconnect by itself with `reset_cause` 64 and an `uptime` that restarted during the block.

## Troubleshooting

### Common Issues

1. **No P1 data**: Check cable connections and smart meter compatibility
2. **WiFi connection fails**: Verify SSID/password in `arduino_secrets.h`
3. **MQTT not connecting**: Check broker IP, credentials, and network access. If the serial log shows WiFi connected but each MQTT attempt fails after about 20 s with `rc=-2`, the network is dropping the packets: allow the board's IP to reach the broker's MQTT port. A replacement board has a new MAC address, so it needs its own DHCP reservation or firewall rule
4. **Data stops after 1 minute**: Ensure proper MQTT client type for your broker

### Recent Fixes Applied

This project has been thoroughly debugged and stabilized:

- ✅ Fixed WiFiClient type for non-SSL MQTT connections
- ✅ Added MQTT loop to main application loop
- ✅ Removed excessive debug publishing
- ✅ Implemented non-blocking connection handling
- ✅ Added robust error recovery

See `ANALYSIS.md` and `FIXES_APPLIED.md` for detailed fix documentation.

## Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Submit a pull request

## License

This project is licensed under the MIT License - see below for details:

```
MIT License

Copyright (c) 2026 jfran

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Acknowledgments

- P1 protocol specification from DSMR and European smart meter standards
- Arduino and PlatformIO communities
- MQTT.org for messaging protocol documentation