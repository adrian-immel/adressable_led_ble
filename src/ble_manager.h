#pragma once

#include <Arduino.h>
#include <string>

// The ESP32 Arduino core ships two different BLE APIs:
//   * 3.x and older:  <BLEDevice.h>  (BLEDevice / BLEServer / BLECharacteristic)
//   * 4.x:            <BLE.h>        (BLE.begin() / BLE.createServer() / ...)
// Support both so the firmware builds regardless of the installed platform.
#if __has_include(<BLE.h>)
#include <BLE.h>
#define LEDCTRL_BLE_NEW_API 1
#else
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#define LEDCTRL_BLE_NEW_API 0
#endif

class AnimationEngine;

// Thin wrapper around the BLE stack: owns the server / service /
// characteristic, handles connect events and dispatches incoming commands.
class BleManager {
 public:
  explicit BleManager(AnimationEngine& engine);

  void begin();
  // Call every loop iteration: restarts advertising after a disconnect.
  void loop();

  bool isConnected() const { return connected_; }

  // Send the current engine status to the connected client.
  void notifyStatus(const std::string& status);

#if !LEDCTRL_BLE_NEW_API
  // Bridges used by the legacy BLE callback classes.
  void onLegacyConnect() { handleConnect(); }
  void onLegacyDisconnect() { handleDisconnect(); }
  void onLegacyCommand(const std::string& command) { handleCommand(command); }
#endif

 private:
  void handleConnect();
  void handleDisconnect();
  void handleCommand(const std::string& command);
  void handleColor(const std::string& args);

  AnimationEngine& engine_;
  bool connected_ = false;
  bool wasConnected_ = false;
  unsigned long lastDisconnectMs_ = 0;

#if LEDCTRL_BLE_NEW_API
  BLEServer server_;
  BLECharacteristic characteristic_;
#else
  BLEServer* server_ = nullptr;
  BLECharacteristic* characteristic_ = nullptr;
#endif
};
