// ESP32 WS2812 BLE controller
//
// main.cpp is intentionally thin: it owns the AnimationEngine and BleManager
// instances and wires them together. All animation logic lives in
// animations.*, all BLE handling in ble_manager.*, all constants in config.h.

#include <Arduino.h>

#include "animations.h"
#include "ble_manager.h"
#include "config.h"
#include "main.h"

namespace {
AnimationEngine engine;
BleManager ble(engine);
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("ESP32 WS2812 BLE controller starting...");

  engine.begin();
  ble.begin();

  Serial.println("Ready. Commands: ON OFF CLEAR STATUS");
  Serial.println("  COLOR:r,g,b  BRIGHTNESS:0-255  MODE:0-23  SPEED:1-100");
}

void loop() {
  engine.step();
  ble.loop();
}
