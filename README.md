# Call Light Matter Controller

Simple Matter-enabled light controller for the VST Call Light hardware.

## Hardware

- ESP32-S3
- 5× WS2812B NeoPixels on GPIO 34

## Features

- **ON**: Light turns RED
- **OFF**: Light turns OFF
- Matter commissioning via QR code or manual pairing code

## Setup

### 1. Install Arduino ESP32 Core v3.x

Matter support requires **arduino-esp32 v3.0.0 or newer**.

```bash
# Add ESP32 board manager URL (if not already added):
# https://espressif.github.io/arduino-esp32/package_esp32_index.json

arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
```

### 2. Install Adafruit NeoPixel Library

```bash
arduino-cli lib install "Adafruit NeoPixel"
```

### 3. Configure WiFi

Edit `call-light-matter.ino` and update:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
```

### 4. Build and Upload

```bash
cd /home/praneet/Downloads/call-light-matter

# Compile
arduino-cli compile --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=default_8MB .

# Upload (adjust port as needed)
arduino-cli upload --fqbn esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=default_8MB -p /dev/ttyACM0 .
```

## Commissioning

1. After flashing, open Serial Monitor at 115200 baud
2. The device will show:
   - Manual pairing code
   - QR code URL
3. Use a Matter controller app to commission:
   - **Apple Home** (iOS 16.1+)
   - **Google Home** (Android)
   - **Amazon Alexa**
   - **Samsung SmartThings**
   - **chip-tool** (command line)

### Using chip-tool (Linux)

```bash
# Commission
chip-tool pairing code 1 <MANUAL_PAIRING_CODE>

# Turn ON (red)
chip-tool onoff on 1 1

# Turn OFF
chip-tool onoff off 1 1
```

## LED Indicators

| State | LED Color |
|-------|-----------|
| Commissioning mode | Blue blinking |
| Ready/Connected | Green flash |
| Light ON | Red solid |
| Light OFF | Off |

## Troubleshooting

### "Matter.h not found"
Ensure you have arduino-esp32 v3.0.0 or newer installed.

### WiFi not connecting
- Check SSID and password
- Ensure 2.4GHz network (Matter doesn't support 5GHz initially)

### Commissioning fails
- Ensure device and controller are on same network
- Try factory reset: reflash the firmware
