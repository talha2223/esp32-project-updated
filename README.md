# ESP32 WiFi Phisher

A comprehensive WiFi security research and penetration testing firmware for ESP32 microcontrollers. Built with ESP-IDF and PlatformIO, it provides a full-featured web-based interface and standalone OLED mode for authorized security assessments.

---

> **DISCLAIMER:** This project is strictly for educational purposes and authorized security testing only. Unauthorized use of this software against networks you do not own or have explicit permission to test is illegal and unethical. The authors assume no liability for misuse. Always obtain written permission before performing any security testing.

---

## Features

### WiFi Attacks
- **Evil Twin Attack** -- Creates a rogue AP mimicking a target network, tricking clients into connecting. Supports both 2.4GHz and 5GHz targets with RSSI tracking and automatic deauthentication before cloning.
- **Karma Attack** -- Sniffs probe requests from devices looking for known networks and spoofs responses to lure them to a rogue AP.
- **Deauthentication Engine** -- Broadcast, targeted, CSA-based, EAPOL, negative TX power, and PMKID injection attacks. Includes channel switching and target selection.
- **Beacon Flood** -- Floods the area with fake AP beacons.
- **Wi-Fi 6 Attacks** -- NAV abuse, WPA3 SAE flood, and advanced frame injection techniques.

### Credential Capture
- **Aircrack Integration** -- Captures WPA/WPA2/WPA3 handshakes and verifies passwords offline using PBKDF2-HMAC-SHA1 (mbedTLS). Supports PMKID verification.
- **EAPOL 4-Way Handshake Capture** -- Full 4-state handshake capture with packet sniffing and client tracking.

### Man-in-the-Middle
- **MITM Proxy** -- DNS and HTTP logging, client tracking, and captive portal configuration.
- **Custom DNS Server** -- Redirects all DNS queries to the device for captive portal attacks.
- **Captive Portal** -- Built-in phishing templates for social media and network login pages.

### Bluetooth
- **BLE Jammer** -- Flooding random BLE advertisements to disrupt nearby Bluetooth devices.
- **BLE Scanner** -- Scans for nearby Bluetooth Low Energy devices.

### Standalone Mode (OLED + Keypad)
- Full menu-driven UI on a 128x64 OLED display with 3-button keypad navigation.
- No phone or computer required -- operate entirely from the device.
- Includes target scanning, attack control, password verification, LED/music control, and games.

### Extras
- **Hacker Pet** -- Tamagotchi-style pet with EXP, leveling, and mood system (NVS-persisted).
- **6 Mini Games** -- Mario Runner, Space Shooter, Pong, Snake, Fighter, Hill Climb.
- **LED Effects** -- 10 patterns: rainbow, breathing, chase, strobe, matrix rain, VU meter, fire, heartbeat, police, color fade.
- **Music Player** -- Buzzer melodies: Pirates of the Caribbean, Mario Theme, Star Wars.
- **Timer System** -- Stopwatch and alarm functionality via esp_timer.
- **OTA Firmware Upgrade** -- Update firmware wirelessly through the web interface.

---

## Supported Boards

| Board | Environment | CPU | Notes |
|-------|-------------|-----|-------|
| ESP32 DevKit | `esp32` | 240 MHz | Full features, Bluetooth enabled |
| ESP32 (Standalone) | `esp32-standalone` | 240 MHz | OLED + Keypad mode, no Bluetooth |
| ESP32 (Lite) | `esp32-standalone-lite` | 240 MHz | Lightweight standalone build |
| ESP32-S2 | `esp32s2` | 240 MHz | Bluetooth disabled (hardware limitation) |
| ESP32-S3 | `esp32s3` | 240 MHz | Full features, Bluetooth enabled |
| ESP32-S3 Cardputer | `cardputer` | 240 MHz | M5Stack Cardputer support |
| ESP32-C3 | `esp32c3` | 160 MHz | No Bluetooth classic |
| ESP32-C5 | `esp32c5` | -- | Custom board definition included |

---

## Prerequisites

### Software
- [PlatformIO](https://platformio.org/install) (CLI or VS Code extension)
- Python 3.6+ (required by PlatformIO)
- Git

### Hardware
- Any supported ESP32 board from the table above
- USB cable for flashing
- (Standalone mode) SSD1306 OLED 128x64 display + 3 push buttons
- (Optional) WS2812 LED strip, passive buzzer

---

## Quick Start

### 1. Clone the Repository

```bash
git clone https://github.com/talha2223/esp32-project-updated.git
cd esp32-project-updated
```

### 2. Install PlatformIO

If you don't have PlatformIO installed:

```bash
pip install platformio
```

Or install the [PlatformIO IDE extension](https://platformio.org/install/ide?install=vscode) for VS Code.

### 3. Build the Firmware

For a standard ESP32 with web interface:

```bash
pio run -e esp32
```

For standalone mode with OLED display:

```bash
pio run -e esp32-standalone
```

### 4. Flash to Device

Connect your ESP32 via USB and run:

```bash
pio run -e esp32 --target upload
```

### 5. Post-Install (Important)

After the first flash, run the patching script to enable raw frame injection. This weakens the `ieee80211_raw_frame_sanity_check` function in the ESP32 WiFi library, which is required for deauth and other raw frame attacks.

**Windows:**
```bash
tools\libwifi_mod.bat
```

**Linux/macOS:**
```bash
cd tools
python3 libwifi_mod.py
```

> You must re-run this script after every firmware update.

### 6. Access the Device

After flashing, the ESP32 creates a WiFi access point:

| Setting | Default Value |
|---------|---------------|
| SSID | `ESP32-Phisher` |
| Password | `change_me_123` |
| IP Address | `192.168.4.1` |

Connect to the AP and open `http://192.168.4.1` in your browser.

### 7. API Authentication

On first boot, the device generates a **random 32-character hex token** for API authentication. Check the **serial console** (115200 baud) to find your token. This token is required for all WebSocket API commands.

---

## Build Environments

| Command | Target | Description |
|---------|--------|-------------|
| `pio run -e esp32` | ESP32 | Standard build with web UI + Bluetooth |
| `pio run -e esp32-standalone` | ESP32 | Standalone OLED + keypad, no BT |
| `pio run -e esp32-standalone-lite` | ESP32 | Lightweight standalone build |
| `pio run -e esp32s2` | ESP32-S2 | S2 variant |
| `pio run -e esp32s3` | ESP32-S3 | S3 variant with Bluetooth |
| `pio run -e esp32c3` | ESP32-C3 | RISC-V variant, 160 MHz |
| `pio run -e cardputer` | ESP32-S3 | M5Stack Cardputer |
| `pio run -e esp32c5` | ESP32-C5 | C5 variant |

Change the upload port in `platformio.ini` if your device is not on `COM4`:

```ini
upload_port = COM3  ; or /dev/ttyUSB0 on Linux
```

---

## Project Structure

```
.
├── src/                # Main firmware source (C)
│   ├── main.c          # Boot sequence
│   ├── server.c        # HTTP + WebSocket server
│   ├── server_api.c    # WebSocket API commands
│   ├── wifiMng.c       # WiFi management
│   ├── evil_twin.c     # Evil Twin attack
│   ├── deauther.c      # Deauthentication engine
│   ├── karma_attack.c  # Karma attack
│   ├── sniffer.c       # 802.11 packet sniffer
│   ├── aircrack.c      # WPA handshake verification
│   ├── wifi_attacks.c  # Raw frame construction
│   ├── dns.c           # Captive DNS server
│   ├── mitm.c          # Man-in-the-middle proxy
│   ├── bt_attacks.c    # Bluetooth Low Energy attacks
│   ├── standalone_ui.c # OLED standalone interface
│   ├── game_engine.c   # Mini games
│   ├── hacker_pet.c    # Tamagotchi pet
│   ├── hardware.c      # Buzzer + LED control
│   ├── led_patterns.c  # LED effect patterns
│   ├── music_player.c  # Buzzer melodies
│   ├── timer_system.c  # Stopwatch/alarm
│   ├── config.c        # NVS configuration
│   └── passwordMng.c   # Password file storage
├── include/            # Header files
├── data/               # Web UI assets (SPA, captive portals)
├── lib/                # Local libraries (libwifi, libpcap)
├── scripts/            # Build scripts (merge_bins.py)
├── tools/              # Post-install patching tools
├── ai-firmware/        # AI News firmware sub-project
├── doc/                # Reference papers
├── screenshots/        # Web UI screenshots
├── dist/               # Pre-built binaries
├── platformio.ini      # Build configuration
├── CMakeLists.txt      # ESP-IDF cmake config
├── partition.csv       # Flash partition layout
└── sdkconfig.defaults  # Default SDK configuration
```

---

## Configuration

### Change WiFi Credentials

Edit `include/config.h`:

```c
#define DEFAULT_WIFI_SSID     "ESP32-Phisher"
#define DEFAULT_WIFI_PASSWORD "change_me_123"
#define DEFAULT_WIFI_CHANNEL  1
```

Or change them through the web interface at runtime (saved to NVS).

### Partition Layout

| Partition | Size | Purpose |
|-----------|------|---------|
| nvs | 24 KB | Non-volatile storage (config, passwords) |
| phy_init | 4 KB | PHY calibration data |
| factory | 2 MB | Main firmware application |
| spiffs | 1.95 MB | Web UI files, captive portal pages |

---

## Contributing

Contributions are welcome! You can:

- Improve phishing scenarios and captive portal templates
- Optimize performance and memory usage
- Add new attack vectors or features
- Fix bugs and improve error handling
- Improve documentation

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/my-feature`)
3. Commit your changes (`git commit -m "Add my feature"`)
4. Push to the branch (`git push origin feature/my-feature`)
5. Open a Pull Request

---

## License

This project is provided as-is for educational purposes.

---

## Credits

- Built with [ESP-IDF](https://docs.espressif.com/projects/esp-idf/) and [PlatformIO](https://platformio.org/)
- WiFi frame library: `libwifi`
- Packet capture library: `libpcap`
- Reference papers in `doc/` directory
