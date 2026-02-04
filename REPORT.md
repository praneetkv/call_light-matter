# Matter Protocol Implementation on VST Call Light

## Report: Enabling Matter-Based Control on Existing Call Light Hardware

**Date:** February 2026
**Hardware:** VST Call Light (ESP32-S3 + WS2812B NeoPixels)
**Project Location:** `/home/praneet/Downloads/call-light-matter/`

---

## 1. What is Matter?

### 1.1 Overview

Matter is an open-source, royalty-free connectivity standard for smart home devices. It was developed by the **Connectivity Standards Alliance (CSA)** with backing from Apple, Google, Amazon, Samsung, and over 500 other companies.

Before Matter, smart home devices were fragmented — a device built for Apple HomeKit wouldn't work with Google Home or Amazon Alexa without separate integrations. Matter solves this by providing a single, unified protocol that all ecosystems support.

### 1.2 Key Properties of Matter

| Property | Description |
|----------|-------------|
| **IP-based** | Runs over standard IP networks (WiFi, Ethernet, Thread) |
| **Local-first** | Devices communicate directly on the local network, no cloud required |
| **Secure by design** | Uses certificate-based authentication, encrypted communication |
| **Interoperable** | One device works with Apple Home, Google Home, Amazon Alexa, Samsung SmartThings |
| **Open source** | Reference implementation is publicly available (connectedhomeip repository) |

### 1.3 Matter Protocol Stack

```
┌──────────────────────────────────────┐
│         Application Layer            │  ← Device types (Light, Switch, Sensor)
├──────────────────────────────────────┤
│         Data Model Layer             │  ← Nodes, Endpoints, Clusters, Attributes
├──────────────────────────────────────┤
│      Interaction Model Layer         │  ← Read, Write, Invoke, Subscribe
├──────────────────────────────────────┤
│         Security Layer               │  ← CASE/PASE sessions, certificates
├──────────────────────────────────────┤
│        Message Layer                 │  ← Message framing, reliability
├──────────────────────────────────────┤
│        Transport Layer               │  ← UDP (MRP - Message Reliability Protocol)
├──────────────────────────────────────┤
│        Network Layer                 │  ← IPv6 (WiFi, Thread, Ethernet)
├──────────────────────────────────────┤
│     Commissioning Transport          │  ← BLE (for initial device setup)
└──────────────────────────────────────┘
```

### 1.4 Matter Data Model Concepts

Matter organizes device capabilities using a hierarchical data model:

- **Node**: A single addressable device on the network (e.g., one ESP32)
- **Endpoint**: A logical function within a node (e.g., endpoint 1 = a light)
  - Endpoint 0 is always the "Root Node" with device-level information
- **Cluster**: A collection of related features (e.g., the OnOff cluster handles on/off state)
  - **Server cluster**: The device implements the feature (e.g., the light has an OnOff server)
  - **Client cluster**: A controller that sends commands (e.g., chip-tool has an OnOff client)
- **Attribute**: A data value within a cluster that can be read or written (e.g., `OnOff` attribute is `true` or `false`)
- **Command**: An action that can be invoked (e.g., `On`, `Off`, `Toggle`)
- **Event**: A notification of something that happened (e.g., state changed)

For this project, the data model is:

```
Node (ESP32-S3, Node ID: 1)
├── Endpoint 0: Root Node
│   ├── Basic Information Cluster (device name, vendor, etc.)
│   ├── General Commissioning Cluster
│   ├── Network Commissioning Cluster
│   └── ... (standard root clusters)
└── Endpoint 1: On/Off Light
    ├── OnOff Cluster (server)
    │   ├── Attribute: OnOff (bool) — current state
    │   ├── Command: On()
    │   ├── Command: Off()
    │   └── Command: Toggle()
    ├── Descriptor Cluster
    └── Identify Cluster
```

### 1.5 Commissioning (Device Setup)

Commissioning is the process of securely adding a new device to a Matter network ("fabric"). It involves:

1. **Discovery**: The controller finds the device via BLE advertising or mDNS
2. **PASE (Passcode Authenticated Session Establishment)**: A secure session is created using a shared passcode (e.g., 20202021). This proves the user physically has access to the device
3. **Credential exchange**: The controller sends WiFi/Thread credentials and security certificates
4. **CASE (Certificate Authenticated Session Establishment)**: Once on the network, a certificate-based session is established for ongoing communication
5. **Fabric joining**: The device becomes part of the controller's "fabric" (trust domain)

In this project, commissioning uses **BLE** as the transport:

```
chip-tool ──BLE──► ESP32: "Here are WiFi credentials + certificates"
chip-tool ◄─BLE── ESP32: "Got it, joining WiFi now"
ESP32 connects to WiFi
chip-tool ──WiFi──► ESP32: Complete commissioning over IP
```

---

## 2. Hardware Platform

### 2.1 Existing Call Light Hardware

The project reuses the existing VST Call Light hardware without any modifications:

| Component | Specification |
|-----------|--------------|
| **MCU** | ESP32-S3 (QFN56, revision v0.2) |
| **Flash** | 8MB embedded (GD) |
| **WiFi** | 802.11 b/g/n (2.4 GHz) |
| **Bluetooth** | BLE 5.0 |
| **LEDs** | 5x WS2812B NeoPixels (addressable RGB) |
| **LED Pin** | GPIO 34 |
| **LED Topology** | Star formation (all 5 LEDs on a single data pin) |
| **USB** | USB-Serial/JTAG (CDC on boot) |
| **MAC Address** | 64:E8:33:5F:8B:C0 |

### 2.2 Why ESP32-S3 Supports Matter

The ESP32-S3 is well-suited for Matter because:

- **WiFi**: Required for Matter-over-WiFi communication
- **BLE**: Required for BLE-based commissioning
- **Dual-core**: Allows the Matter stack to run on one core while application logic runs on the other
- **Sufficient flash/RAM**: Matter stack requires ~1.9MB flash and ~113KB RAM — the ESP32-S3 with 8MB flash handles this comfortably
- **Espressif support**: Espressif (ESP32 manufacturer) is a CSA member and actively maintains Matter support in their Arduino core

---

## 3. Software Implementation

### 3.1 Development Environment

| Tool | Version | Purpose |
|------|---------|---------|
| Arduino CLI | - | Build and upload firmware |
| arduino-esp32 core | 3.3.0 | ESP32 Arduino framework with Matter support |
| Adafruit NeoPixel | 1.15.2 | WS2812B LED driver |
| Matter library | 3.3.0 (bundled) | Arduino Matter API (wraps esp-matter SDK) |
| chip-tool | Built from source | Matter controller for commissioning and commands |

### 3.2 Build Configuration

**File: `sketch.yaml`**

```yaml
name: call-light-matter
default_profile: esp32s3

profiles:
  esp32s3:
    fqbn: esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PartitionScheme=default_8MB
    platforms:
      - platform: esp32:esp32 (3.3.0)
        platform_index_url: https://espressif.github.io/arduino-esp32/package_esp32_index.json
    libraries:
      - Adafruit NeoPixel (1.15.2)
```

Key build parameters:
- **Platform**: esp32:esp32 v3.3.0 (v3.x is required for Matter support)
- **Board**: esp32s3
- **CDC on Boot**: Enabled (USB serial for debugging)
- **Flash Size**: 8MB
- **Partition Scheme**: default_8MB (includes NVS for Matter storage)

### 3.3 Firmware Resource Usage

| Resource | Used | Available | Usage |
|----------|------|-----------|-------|
| Program Flash | 1,887,963 bytes | 3,342,336 bytes | 56% |
| Dynamic RAM | 113,412 bytes | 327,680 bytes | 34% |

### 3.4 Firmware Code

**File: `call-light-matter.ino`** (84 lines)

```cpp
#include <Matter.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

#define LED_PIN     34
#define LED_COUNT   5

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
MatterOnOffLight matterLight;

// Called by the Matter stack when a controller sends On/Off command
bool onMatterLightChange(bool state) {
  Serial.printf("[Matter] Light command received: %s\n", state ? "ON" : "OFF");
  if (state) {
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, strip.Color(255, 0, 0));  // RED
    }
  } else {
    strip.clear();  // OFF
  }
  strip.show();
  return true;  // Tell Matter stack: command handled successfully
}

void setup() {
  Serial.begin(115200);

  // 1. Initialize hardware
  strip.begin();
  strip.setBrightness(128);
  strip.clear();
  strip.show();

  // 2. Register Matter endpoint (BEFORE Matter.begin)
  matterLight.begin();
  matterLight.onChange(onMatterLightChange);

  // 3. Start Matter stack
  //    - If not commissioned: starts BLE advertising
  //    - If commissioned: connects to WiFi, starts UDP server on port 5540
  Matter.begin();
}

void loop() {
  // Matter stack runs in background via FreeRTOS tasks
  // Nothing needed here for basic operation
  if (!Matter.isDeviceCommissioned()) return;
  if (!Matter.isDeviceConnected()) return;
  delay(10);
}
```

### 3.5 Code Walkthrough

**Initialization order matters:**

1. `matterLight.begin()` — Registers the OnOff Light endpoint with the Matter data model
2. `matterLight.onChange(callback)` — Sets the function to call when a command arrives
3. `Matter.begin()` — Starts the entire Matter stack (this must be called LAST, after all endpoints are registered)

**What `Matter.begin()` does internally:**

- Initializes the esp-matter SDK
- Sets up NVS (Non-Volatile Storage) for persisting commissioning data
- If not commissioned: starts BLE advertising with device info
- If already commissioned: initializes WiFi with stored credentials, starts the Matter UDP server on port 5540, and begins listening for commands
- Starts background FreeRTOS tasks for protocol handling

**The callback function:**

When chip-tool sends `onoff on 1 1`, the following chain occurs:

```
UDP packet arrives at port 5540
  → Matter message layer decodes and decrypts
    → Interaction model identifies it as an InvokeRequest
      → OnOff cluster server processes the "On" command
        → onMatterLightChange(true) is called
          → NeoPixels set to red
            → return true (success reported back to chip-tool)
```

### 3.6 Critical Design Decision: No Manual WiFi

The Arduino ESP32 core v3.3.0 has `CONFIG_ENABLE_CHIPOBLE=y` compiled into the SDK. This means the Matter stack manages the WiFi lifecycle:

- **Before commissioning**: WiFi is OFF, BLE is ON (advertising)
- **During commissioning**: chip-tool sends WiFi SSID and password over BLE
- **After commissioning**: WiFi is ON (with credentials stored in NVS), BLE is OFF

Manually calling `WiFi.begin()` before `Matter.begin()` breaks this flow because the Matter stack cannot control the WiFi/BLE state machine. This was the primary bug encountered during development (see Section 5).

---

## 4. Controller: chip-tool

### 4.1 What is chip-tool?

chip-tool is the official **command-line Matter controller** from the connectedhomeip project. It acts as a Matter commissioner and controller — similar to what the Google Home or Apple Home app does, but from the terminal.

### 4.2 Installation

chip-tool was built from source because the snap package had sandbox restrictions blocking BLE and mDNS:

```bash
cd /tmp
git clone --depth 1 https://github.com/project-chip/connectedhomeip.git chip-build
cd chip-build
./scripts/checkout_submodules.py --shallow --platform linux
bash -c 'source scripts/bootstrap.sh'
bash -c 'source scripts/activate.sh && \
  ./scripts/build/build_examples.py --target linux-x64-chip-tool build'
```

The resulting binary is at: `/tmp/chip-build/out/linux-x64-chip-tool/chip-tool`
(copied to `/tmp/chip-tool-local` for convenience)

### 4.3 Usage

**Commissioning (one-time):**

```bash
/tmp/chip-tool-local pairing ble-wifi <node-id> <wifi-ssid> <wifi-pass> <passcode> <discriminator>
/tmp/chip-tool-local pairing ble-wifi 1 "praneet" "vstpro12345" 20202021 3840
```

| Parameter | Value | Meaning |
|-----------|-------|---------|
| node-id | 1 | ID assigned to this device |
| wifi-ssid | "praneet" | WiFi network name |
| wifi-pass | "vstpro12345" | WiFi password |
| passcode | 20202021 | Device setup PIN (default test value) |
| discriminator | 3840 | 12-bit identifier for this device (0xF00) |

**Controlling the light:**

```bash
# Turn ON (red)
/tmp/chip-tool-local onoff on 1 1

# Turn OFF
/tmp/chip-tool-local onoff off 1 1

# Toggle
/tmp/chip-tool-local onoff toggle 1 1

# Read current state
/tmp/chip-tool-local onoff read on-off 1 1
```

**Decommissioning (factory reset):**

```bash
/tmp/chip-tool-local pairing unpair 1
```

---

## 5. Challenges Encountered During Development

### 5.1 Manual WiFi Conflicting with Matter BLE Commissioning

**Problem**: The initial firmware called `WiFi.begin(ssid, password)` before `Matter.begin()`. The device connected to WiFi and reported "ready for commissioning", but never responded to any commissioning attempts.

**Root cause**: The ESP32 Arduino core has `CONFIG_ENABLE_CHIPOBLE=y` compiled in. This configures the Matter stack to use BLE for commissioning and manage WiFi internally. Manually starting WiFi prevented the Matter stack from controlling the network lifecycle.

**Solution**: Removed all manual WiFi code. Let the Matter stack handle WiFi through the BLE commissioning flow.

### 5.2 Blocking Loops in setup()

**Problem**: An intermediate firmware version had `while (!Matter.isDeviceCommissioned()) { delay(200); }` in `setup()`, blocking the main thread.

**Root cause**: Although the Matter stack runs on background FreeRTOS tasks, blocking the Arduino main loop can prevent certain callbacks from executing.

**Solution**: Moved commissioning checks to `loop()` with non-blocking returns.

### 5.3 chip-tool snap Sandbox Restrictions

**Problem**: The snap-packaged chip-tool could not access BLE (`GDBus.Error:org.bluez.Error.NotReady`) or perform mDNS discovery.

**Root cause**: Snap sandboxing restricted access to system D-Bus (BlueZ) and multicast networking.

**Solution**: Built chip-tool from source, which runs without sandbox restrictions.

### 5.4 Bluetooth Adapter Powered Off

**Problem**: BLE commissioning failed even with the source-built chip-tool.

**Root cause**: The Linux Bluetooth adapter (hci0) was in DOWN state.

**Solution**: `sudo hciconfig hci0 up` to enable the adapter.

### 5.5 mDNS Discovery Failures

**Problem**: `chip-tool pairing onnetwork` and `chip-tool pairing code` always timed out on mDNS resolution.

**Root cause**: Multiple factors — the device wasn't advertising mDNS because it was configured for BLE commissioning, and there may have been network multicast issues between the Ethernet and WiFi interfaces.

**Solution**: Used BLE commissioning (`ble-wifi`) instead of network-based commissioning, which bypasses mDNS entirely for the initial setup.

---

## 6. Complete System Flow

### 6.1 First Boot (Uncommissioned)

```
Power On
  │
  ├── ESP32-S3 boots (ESP-ROM → bootloader → application)
  ├── NeoPixels initialized (all OFF)
  ├── Matter endpoint registered (OnOff Light on Endpoint 1)
  ├── Matter.begin() called
  │     ├── NVS checked: no commissioning data found
  │     ├── BLE advertising started
  │     │     Service UUID: indicates Matter commissioning
  │     │     Advertising data: discriminator (3840), vendor ID, product ID
  │     └── Device enters commissioning mode
  │
  ├── Serial output:
  │     "Device is NOT commissioned"
  │     "Manual pairing code: 34970112332"
  │
  └── Waiting for commissioner...
```

### 6.2 Commissioning

```
User runs: chip-tool pairing ble-wifi 1 "praneet" "vstpro12345" 20202021 3840
  │
  ├── chip-tool starts BLE scan
  ├── Finds ESP32 advertising with matching discriminator (3840)
  ├── PASE session established using passcode (20202021)
  │     └── Verifies user has physical access to device
  ├── chip-tool sends WiFi credentials ("praneet" / "vstpro12345") over BLE
  ├── ESP32 connects to WiFi, gets IP address
  ├── Device attestation verified
  ├── NOC (Node Operational Certificate) installed on ESP32
  ├── ESP32 joins the fabric
  ├── CASE session established (certificate-based)
  ├── BLE connection closed
  │
  └── "Device commissioning completed with success"
      ESP32 stores all credentials in NVS (persists across reboots)
```

### 6.3 Subsequent Boots (Commissioned)

```
Power On
  │
  ├── ESP32-S3 boots
  ├── NeoPixels initialized (all OFF)
  ├── Matter endpoint registered
  ├── Matter.begin() called
  │     ├── NVS checked: commissioning data found
  │     ├── WiFi started with stored credentials
  │     ├── Matter UDP server started on port 5540
  │     └── Device operational
  │
  └── Ready for commands (no BLE needed)
```

### 6.4 Command Execution

```
User runs: chip-tool onoff on 1 1
  │
  ├── chip-tool resolves node 1 (via stored operational info or mDNS)
  ├── CASE session established (or reused if cached)
  ├── InvokeRequest message created:
  │     Endpoint: 1, Cluster: 0x0006 (OnOff), Command: 0x0001 (On)
  ├── Message encrypted with session key
  ├── UDP packet sent to ESP32 IP:5540
  │
  ├── ESP32 receives packet
  │     ├── Decrypt and verify
  │     ├── Route to OnOff cluster on Endpoint 1
  │     ├── Call onMatterLightChange(true)
  │     │     └── Set 5 NeoPixels to RED (255, 0, 0)
  │     └── Send InvokeResponse (status: SUCCESS)
  │
  └── chip-tool prints: "status = 0x00 (SUCCESS)"
```

---

## 7. Potential Improvements

### 7.1 Add Color Control

Replace `MatterOnOffLight` with `MatterColorLight` or `MatterEnhancedColorLight` to enable full RGB control via Matter. This would allow controllers to set any color, not just red.

```cpp
MatterColorLight colorLight;
// Enables: chip-tool colorcontrol move-to-hue-and-saturation <hue> <sat> 0 0 0 1 1
```

### 7.2 Add Brightness Control

Use `MatterDimmableLight` to support brightness levels (0-254) in addition to on/off.

```cpp
MatterDimmableLight dimmableLight;
// Enables: chip-tool levelcontrol move-to-level <level> 0 0 0 1 1
```

### 7.3 Flash/Blink Patterns

Implement custom Matter clusters or use the Identify cluster to trigger flashing patterns (similar to the original call-light's flash speed feature).

### 7.4 Persist Light State

Use the Arduino `Preferences` library to save the last light state to NVS. On reboot, restore the previous state:

```cpp
Preferences pref;
pref.begin("light", false);
bool lastState = pref.getBool("on", false);
```

### 7.5 Decommissioning Button

Add a physical button (BOOT button on GPIO 0) that, when held for 5 seconds, calls `Matter.decommission()` to factory reset the Matter state. Currently, decommissioning requires chip-tool.

### 7.6 OTA Firmware Updates

The original call-light supports OTA via BLE. A Matter-based OTA update mechanism could be implemented using the Matter OTA Software Update cluster, allowing firmware updates over WiFi.

### 7.7 Multi-Admin Support

Matter supports multiple fabrics, meaning the same device could be controlled by both Google Home and Apple Home simultaneously. The current implementation supports this natively through the Matter stack.

### 7.8 Audio Integration

The original call-light has I2S audio hardware (GPIO 35/36/37). A future version could expose the ringtone as a Matter endpoint, though there is no standard Matter cluster for audio playback.

### 7.9 Production Security

The current implementation uses the **default test passcode** (20202021) and **test vendor/product IDs**. For production:

- Generate unique passcodes per device
- Register with CSA for vendor ID and product ID
- Use proper Device Attestation Certificates (DAC) instead of test certificates
- Implement Certification Declaration (CD)

### 7.10 Move chip-tool to System Path

Currently chip-tool is at `/tmp/chip-tool-local`. For permanent use:

```bash
sudo cp /tmp/chip-tool-local /usr/local/bin/chip-tool
```

---

## 8. File Structure

```
/home/praneet/Downloads/call-light-matter/
├── call-light-matter.ino    # Main firmware (84 lines)
├── sketch.yaml              # Arduino CLI build configuration
├── README.md                # Setup and usage instructions
└── REPORT.md                # This report
```

---

## 9. References

- [Matter Specification](https://csa-iot.org/all-solutions/matter/) — Connectivity Standards Alliance
- [connectedhomeip](https://github.com/project-chip/connectedhomeip) — Matter open-source reference implementation
- [Arduino ESP32 Matter Library](https://github.com/espressif/arduino-esp32/tree/master/libraries/Matter) — Espressif's Arduino wrapper for esp-matter
- [chip-tool Guide](https://github.com/project-chip/connectedhomeip/blob/master/examples/chip-tool/README.md) — Official chip-tool documentation
