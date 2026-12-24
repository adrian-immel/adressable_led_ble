#include "ble_manager.h"

#include "animations.h"
#include "config.h"

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
namespace {
bool startsWith(const std::string& s, const char* prefix) {
  return s.rfind(prefix, 0) == 0;
}

bool parseUint8(const std::string& s, uint8_t& out) {
  if (s.empty()) return false;
  char* end = nullptr;
  const long value = strtol(s.c_str(), &end, 10);
  if (end == s.c_str() || *end != '\0' || value < 0 || value > 255) {
    return false;
  }
  out = static_cast<uint8_t>(value);
  return true;
}
}  // namespace

#if LEDCTRL_BLE_NEW_API
// ===========================================================================
// ESP32 Arduino core 4.x BLE API
// ===========================================================================
BleManager::BleManager(AnimationEngine& engine) : engine_(engine) {}

void BleManager::begin() {
  const BTStatus initStatus = BLE.begin(cfg::DEVICE_NAME);
  if (!initStatus) {
    Serial.printf("[BLE] init failed: %s\n", initStatus.toString());
    return;
  }
  BLE.setMTU(cfg::BLE_MTU);

  server_ = BLE.createServer();
  if (!server_) {
    Serial.println("[BLE] createServer failed");
    return;
  }

  server_.onConnect([this](BLEServer&, const BLEConnInfo&) { handleConnect(); });
  server_.onDisconnect(
      [this](BLEServer&, const BLEConnInfo&, uint8_t) { handleDisconnect(); });

  BLEService service = server_.createService(BLEUUID(cfg::SERVICE_UUID));
  characteristic_ = service.createCharacteristic(
      BLEUUID(cfg::CHARACTERISTIC_UUID),
      BLEProperty::Read | BLEProperty::Write | BLEProperty::WriteNR |
          BLEProperty::Notify,
      BLEPermission::ReadWriteOpen);

  characteristic_.onWrite([this](BLECharacteristic& chr, const BLEConnInfo&) {
    size_t length = 0;
    const uint8_t* data = chr.getValue(&length);
    if (!data || length == 0) return;
    const std::string value(reinterpret_cast<const char*>(data), length);
    Serial.printf("[BLE] RX: %s\n", value.c_str());
    handleCommand(value);
  });

  characteristic_.setValue(static_cast<const uint8_t*>(nullptr), 0);

  if (!server_.start()) {
    Serial.println("[BLE] server start failed");
    return;
  }

  BLEAdvertising advertising = BLE.getAdvertising();
  advertising.addServiceUUID(BLEUUID(cfg::SERVICE_UUID));
  advertising.setName(cfg::DEVICE_NAME);
  advertising.setScanResponse(true);
  advertising.setMinPreferred(0x06);
  advertising.setMaxPreferred(0x12);
  if (!advertising.start()) {
    Serial.println("[BLE] advertising start failed");
    return;
  }

  Serial.printf("[BLE] Advertising as \"%s\"\n", cfg::DEVICE_NAME);
}

void BleManager::handleConnect() {
  connected_ = true;
  wasConnected_ = true;
  Serial.println("[BLE] Client connected");
  notifyStatus(engine_.statusString());
}

void BleManager::handleDisconnect() {
  connected_ = false;
  lastDisconnectMs_ = millis();
  Serial.println("[BLE] Client disconnected");
}

void BleManager::loop() {
  if (!connected_ && wasConnected_ && (millis() - lastDisconnectMs_ > 400)) {
    wasConnected_ = false;
    BLEAdvertising advertising = BLE.getAdvertising();
    advertising.start();
    Serial.println("[BLE] Advertising restarted");
  }
}

void BleManager::notifyStatus(const std::string& status) {
  if (!characteristic_) return;
  // NOTE: pass explicit data + length. setValue(const char*) would bind to
  // the generic template overload and store the pointer bytes instead of
  // the string contents.
  characteristic_.setValue(reinterpret_cast<const uint8_t*>(status.data()),
                           status.size());
  if (connected_) {
    characteristic_.notify();
  }
  Serial.printf("[BLE] Status: %s\n", status.c_str());
}

#else
// ===========================================================================
// Legacy BLE API (ESP32 Arduino core 3.x and older)
// ===========================================================================
namespace {
class LegacyServerCallbacks : public BLEServerCallbacks {
 public:
  explicit LegacyServerCallbacks(BleManager* owner) : owner_(owner) {}
  void onConnect(BLEServer*) override { owner_->onLegacyConnect(); }
  void onDisconnect(BLEServer*) override { owner_->onLegacyDisconnect(); }

 private:
  BleManager* owner_;
};

class LegacyCommandCallbacks : public BLECharacteristicCallbacks {
 public:
  explicit LegacyCommandCallbacks(BleManager* owner) : owner_(owner) {}
  void onWrite(BLECharacteristic* chr) override {
    const std::string value = chr->getValue();
    if (value.empty()) return;
    Serial.printf("[BLE] RX: %s\n", value.c_str());
    owner_->onLegacyCommand(value);  }

 private:
  BleManager* owner_;
};
}  // namespace

BleManager::BleManager(AnimationEngine& engine) : engine_(engine) {}

void BleManager::begin() {
  BLEDevice::init(cfg::DEVICE_NAME);
  BLEDevice::setMTU(cfg::BLE_MTU);

  server_ = BLEDevice::createServer();
  server_->setCallbacks(new LegacyServerCallbacks(this));

  BLEService* service = server_->createService(cfg::SERVICE_UUID);
  characteristic_ = service->createCharacteristic(
      cfg::CHARACTERISTIC_UUID,
      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
          BLECharacteristic::PROPERTY_NOTIFY |
          BLECharacteristic::PROPERTY_INDICATE);

  characteristic_->setCallbacks(new LegacyCommandCallbacks(this));
  characteristic_->addDescriptor(new BLE2902());
  characteristic_->setValue(static_cast<uint8_t*>(nullptr), 0);

  service->start();

  BLEAdvertising* advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(cfg::SERVICE_UUID);
  advertising->setScanResponse(true);
  advertising->setMinPreferred(0x06);
  advertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();

  Serial.printf("[BLE] Advertising as \"%s\"\n", cfg::DEVICE_NAME);
}

void BleManager::handleConnect() {
  connected_ = true;
  wasConnected_ = true;
  Serial.println("[BLE] Client connected");
  notifyStatus(engine_.statusString());
}

void BleManager::handleDisconnect() {
  connected_ = false;
  lastDisconnectMs_ = millis();
  Serial.println("[BLE] Client disconnected");
}

void BleManager::loop() {
  if (!connected_ && wasConnected_ && (millis() - lastDisconnectMs_ > 400)) {
    wasConnected_ = false;
    BLEDevice::startAdvertising();
    Serial.println("[BLE] Advertising restarted");
  }
}

void BleManager::notifyStatus(const std::string& status) {
  if (!characteristic_) return;
  characteristic_->setValue(
      reinterpret_cast<uint8_t*>(const_cast<char*>(status.data())),
      status.size());
  if (connected_) {
    characteristic_->notify();
  }
  Serial.printf("[BLE] Status: %s\n", status.c_str());
}
#endif

// ---------------------------------------------------------------------------
// Command handling (shared by both BLE APIs)
// ---------------------------------------------------------------------------
void BleManager::handleCommand(const std::string& command) {
  if (command == "ON") {
    engine_.setRunning(true);
  } else if (command == "OFF") {
    engine_.setRunning(false);
  } else if (command == "CLEAR") {
    engine_.clear();
  } else if (command == "STATUS") {
    notifyStatus(engine_.statusString());
    return;
  } else if (startsWith(command, "COLOR:")) {
    handleColor(command.substr(6));
    return;
  } else if (startsWith(command, "BRIGHTNESS:")) {
    uint8_t value = 0;
    if (parseUint8(command.substr(11), value)) engine_.setBrightness(value);
  } else if (startsWith(command, "MODE:")) {
    uint8_t value = 0;
    if (parseUint8(command.substr(5), value)) engine_.setMode(value);
  } else if (startsWith(command, "SPEED:")) {
    uint8_t value = 0;
    if (parseUint8(command.substr(6), value)) engine_.setSpeed(value);
  } else {
    Serial.printf("[BLE] Unknown command: %s\n", command.c_str());
    return;
  }

  // Acknowledge state-changing commands so the UI stays in sync.
  notifyStatus(engine_.statusString());
}

void BleManager::handleColor(const std::string& args) {
  const size_t c1 = args.find(',');
  if (c1 == std::string::npos) return;
  const size_t c2 = args.find(',', c1 + 1);
  if (c2 == std::string::npos) return;

  uint8_t r = 0, g = 0, b = 0;
  if (!parseUint8(args.substr(0, c1), r)) return;
  if (!parseUint8(args.substr(c1 + 1, c2 - c1 - 1), g)) return;
  if (!parseUint8(args.substr(c2 + 1), b)) return;

  engine_.setColor(r, g, b);
  notifyStatus(engine_.statusString());
}
