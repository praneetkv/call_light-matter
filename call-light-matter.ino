/*
 * Call Light Matter Controller
 *
 * Simple Matter-enabled light that turns red when ON, off when OFF.
 * Uses the same hardware as the original call-light project:
 * - ESP32-S3
 * - 5x WS2812B NeoPixels on GPIO 34
 *
 * Commissioning: BLE (chip-tool ble-wifi)
 */

#include <Matter.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

// Hardware configuration (same as original call-light)
#define LED_PIN     34
#define LED_COUNT   5

// NeoPixel strip
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// Matter On/Off Light endpoint
MatterOnOffLight matterLight;

// Callback when Matter light state changes
bool onMatterLightChange(bool state) {
  Serial.printf("[Matter] Light command received: %s\n", state ? "ON" : "OFF");
  if (state) {
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, strip.Color(255, 0, 0));
    }
  } else {
    strip.clear();
  }
  strip.show();
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("=================================");
  Serial.println("Call Light Matter Controller");
  Serial.println("=================================");

  // Initialize NeoPixels
  strip.begin();
  strip.setBrightness(128);
  strip.clear();
  strip.show();
  Serial.println("[LED] NeoPixels initialized");

  // Initialize Matter endpoint BEFORE Matter.begin()
  matterLight.begin();
  matterLight.onChange(onMatterLightChange);

  // Start Matter - this handles BLE advertising and commissioning
  Matter.begin();

  Serial.println("[Matter] Initialized");

  if (!Matter.isDeviceCommissioned()) {
    Serial.println("[Matter] Device is NOT commissioned");
    Serial.println("[Matter] Use: chip-tool pairing ble-wifi 1 <ssid> <pass> 20202021 3840");
    Serial.println("[Matter] Manual pairing code: " + String(Matter.getManualPairingCode()));
    Serial.println("[Matter] QR code URL: " + String(Matter.getOnboardingQRCodeUrl()));
  } else {
    Serial.println("[Matter] Already commissioned");
  }
}

void loop() {
  if (!Matter.isDeviceCommissioned()) {
    return;
  }

  if (!Matter.isDeviceConnected()) {
    return;
  }

  delay(10);
}
