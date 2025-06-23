#include <WS2812FX.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// LED Strip Configuration
#define LED_COUNT 60
#define LED_PIN 2

// BLE UUIDs
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define EFFECT_CHAR_UUID    "87654321-4321-4321-4321-cba987654321"
#define COLOR_CHAR_UUID     "11111111-2222-3333-4444-555555555555"
#define BRIGHTNESS_CHAR_UUID "22222222-3333-4444-5555-666666666666"
#define SPEED_CHAR_UUID     "33333333-4444-5555-6666-777777777777"

WS2812FX ws2812fx = WS2812FX(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

BLEServer* pServer = NULL;
BLECharacteristic* pEffectCharacteristic = NULL;
BLECharacteristic* pColorCharacteristic = NULL;
BLECharacteristic* pBrightnessCharacteristic = NULL;
BLECharacteristic* pSpeedCharacteristic = NULL;
bool deviceConnected = false;

// Effect names array for reference
const char* effectNames[] = {
  "STATIC", "BLINK", "BREATH", "COLOR_WIPE", "COLOR_WIPE_INV", "COLOR_WIPE_REV",
  "COLOR_WIPE_REV_INV", "COLOR_WIPE_RANDOM", "RANDOM_COLOR", "SINGLE_DYNAMIC",
  "MULTI_DYNAMIC", "RAINBOW", "RAINBOW_CYCLE", "SCAN", "DUAL_SCAN", "FADE",
  "THEATER_CHASE", "THEATER_CHASE_RAINBOW", "RUNNING_LIGHTS", "TWINKLE",
  "TWINKLE_RANDOM", "TWINKLE_FADE", "TWINKLE_FADE_RANDOM", "SPARKLE", "FLASH_SPARKLE",
  "HYPER_SPARKLE", "STROBE", "STROBE_RAINBOW", "MULTI_STROBE", "BLINK_RAINBOW",
  "CHASE_WHITE", "CHASE_COLOR", "CHASE_RANDOM", "CHASE_RAINBOW", "CHASE_FLASH",
  "CHASE_FLASH_RANDOM", "CHASE_RAINBOW_WHITE", "CHASE_BLACKOUT", "CHASE_BLACKOUT_RAINBOW",
  "COLOR_SWEEP_RANDOM", "RUNNING_COLOR", "RUNNING_RED_BLUE", "RUNNING_RANDOM",
  "LARSON_SCANNER", "COMET", "FIREWORKS", "FIREWORKS_RANDOM", "MERRY_CHRISTMAS",
  "FIRE_FLICKER", "FIRE_FLICKER_SOFT", "FIRE_FLICKER_INTENSE", "CIRCUS_COMBUSTUS",
  "HALLOWEEN", "BICOLOR_CHASE", "TRICOLOR_CHASE", "ICU"
};

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("Device connected");
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("Device disconnected");
      BLEDevice::startAdvertising();
    }
};

class EffectCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      std::string value = pCharacteristic->getValue();
      if (value.length() > 0) {
        int effectIndex = atoi(value.c_str());
        if (effectIndex >= 0 && effectIndex < MODE_COUNT) {
          ws2812fx.setMode(effectIndex);
          Serial.printf("Effect changed to: %d (%s)\n", effectIndex, effectNames[effectIndex]);
        }
      }
    }
};

class ColorCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      std::string value = pCharacteristic->getValue();
      if (value.length() >= 6) {
        // Expecting hex color format: "RRGGBB"
        long color = strtol(value.c_str(), NULL, 16);
        uint8_t r = (color >> 16) & 0xFF;
        uint8_t g = (color >> 8) & 0xFF;
        uint8_t b = color & 0xFF;
        ws2812fx.setColor(r, g, b);
        Serial.printf("Color changed to: R=%d, G=%d, B=%d\n", r, g, b);
      }
    }
};

class BrightnessCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      std::string value = pCharacteristic->getValue();
      if (value.length() > 0) {
        int brightness = atoi(value.c_str());
        if (brightness >= 0 && brightness <= 255) {
          ws2812fx.setBrightness(brightness);
          Serial.printf("Brightness changed to: %d\n", brightness);
        }
      }
    }
};

class SpeedCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      std::string value = pCharacteristic->getValue();
      if (value.length() > 0) {
        int speed = atoi(value.c_str());
        if (speed >= 10 && speed <= 65000) {
          ws2812fx.setSpeed(speed);
          Serial.printf("Speed changed to: %d\n", speed);
        }
      }
    }
};

void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP32 WS2812 BLE Controller...");

  // Initialize WS2812FX
  ws2812fx.init();
  ws2812fx.setBrightness(50);
  ws2812fx.setSpeed(1000);
  ws2812fx.setColor(0xFF0000); // Red
  ws2812fx.setMode(FX_MODE_STATIC);
  ws2812fx.start();

  // Initialize BLE
  BLEDevice::init("ESP32-LED-Controller");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Effect Characteristic
  pEffectCharacteristic = pService->createCharacteristic(
                      EFFECT_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_WRITE
                    );
  pEffectCharacteristic->setCallbacks(new EffectCallbacks());
  pEffectCharacteristic->setValue("0");

  // Color Characteristic
  pColorCharacteristic = pService->createCharacteristic(
                      COLOR_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_WRITE
                    );
  pColorCharacteristic->setCallbacks(new ColorCallbacks());
  pColorCharacteristic->setValue("FF0000");

  // Brightness Characteristic
  pBrightnessCharacteristic = pService->createCharacteristic(
                      BRIGHTNESS_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_WRITE
                    );
  pBrightnessCharacteristic->setCallbacks(new BrightnessCallbacks());
  pBrightnessCharacteristic->setValue("50");

  // Speed Characteristic
  pSpeedCharacteristic = pService->createCharacteristic(
                      SPEED_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ |
                      BLECharacteristic::PROPERTY_WRITE
                    );
  pSpeedCharacteristic->setCallbacks(new SpeedCallbacks());
  pSpeedCharacteristic->setValue("1000");

  // Start the service
  pService->start();

  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(false);
  pAdvertising->setMinPreferred(0x0);
  BLEDevice::startAdvertising();
  
  Serial.println("BLE service started, waiting for connections...");
  
  // Print available effects
  Serial.println("\nAvailable Effects:");
  for (int i = 0; i < MODE_COUNT; i++) {
    Serial.printf("%d: %s\n", i, effectNames[i]);
  }
  Serial.println("\nBLE Characteristics:");
  Serial.println("Effect: Send effect number (0-" + String(MODE_COUNT-1) + ")");
  Serial.println("Color: Send hex color (e.g., 'FF0000' for red)");
  Serial.println("Brightness: Send value (0-255)");
  Serial.println("Speed: Send value (10-65000, lower = faster)");
}

void loop() {
  ws2812fx.service();
  
  // Optional: Add some status indication
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 10000) { // Print status every 10 seconds
    lastPrint = millis();
    Serial.printf("Status - Connected: %s, Effect: %d, Brightness: %d, Speed: %d\n", 
                  deviceConnected ? "Yes" : "No", 
                  ws2812fx.getMode(), 
                  ws2812fx.getBrightness(), 
                  ws2812fx.getSpeed());
  }
  
  delay(10);
}