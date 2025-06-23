#include <WS2812FX.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// LED Strip Configuration
#define LED_COUNT 38
#define LED_PIN 5

// BLE UUIDs
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define EFFECT_CHAR_UUID    "87654321-4321-4321-4321-cba987654321"
#define COLOR_CHAR_UUID     "11111111-2222-3333-4444-555555555555"
#define BRIGHTNESS_CHAR_UUID "22222222-3333-4444-5555-666666666666"
#define SPEED_CHAR_UUID     "33333333-4444-5555-6666-777777777777"
#define RGB_CHAR_UUID       "44444444-5555-6666-7777-888888888888"

WS2812FX ws2812fx = WS2812FX(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

BLEServer* pServer = NULL;
BLECharacteristic* pEffectCharacteristic = NULL;
BLECharacteristic* pColorCharacteristic = NULL;
BLECharacteristic* pBrightnessCharacteristic = NULL;
BLECharacteristic* pSpeedCharacteristic = NULL;
BLECharacteristic* pRGBCharacteristic = NULL;
bool deviceConnected = false;
bool oldDeviceConnected = false;

// Speed mapping constants
#define MIN_SPEED_VALUE 1
#define MAX_SPEED_VALUE 100
#define MIN_WS2812_SPEED 10
#define MAX_WS2812_SPEED 5000

// RGB effect state
struct RGBState {
  uint8_t r = 255;
  uint8_t g = 0;
  uint8_t b = 0;
  bool isRainbow = false;
  uint32_t lastUpdate = 0;
  uint16_t hue = 0;
};

RGBState rgbState;

// Utility functions
uint32_t mapSpeedValue(int inputSpeed) {
  // Map slider value (1-100) to WS2812FX speed (5000-10, inverted)
  if (inputSpeed < MIN_SPEED_VALUE) inputSpeed = MIN_SPEED_VALUE;
  if (inputSpeed > MAX_SPEED_VALUE) inputSpeed = MAX_SPEED_VALUE;
  
  // Invert the mapping: higher slider value = faster effect (lower WS2812FX speed)
  return map(inputSpeed, MIN_SPEED_VALUE, MAX_SPEED_VALUE, MAX_WS2812_SPEED, MIN_WS2812_SPEED);
}

uint32_t hsvToRgb(uint16_t h, uint8_t s, uint8_t v) {
  uint8_t r, g, b;
  uint8_t region, remainder, p, q, t;

  if (s == 0) {
    r = g = b = v;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  }

  region = h / 43;
  remainder = (h - (region * 43)) * 6;

  p = (v * (255 - s)) >> 8;
  q = (v * (255 - ((s * remainder) >> 8))) >> 8;
  t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;

  switch (region) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
  }

  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
}

void updateRainbowEffect() {
  if (rgbState.isRainbow && millis() - rgbState.lastUpdate > 50) {
    rgbState.hue = (rgbState.hue + 2) % 256;
    uint32_t color = hsvToRgb(rgbState.hue, 255, 255);
    
    rgbState.r = (color >> 16) & 0xFF;
    rgbState.g = (color >> 8) & 0xFF;
    rgbState.b = color & 0xFF;
    
    ws2812fx.setColor(rgbState.r, rgbState.g, rgbState.b);
    rgbState.lastUpdate = millis();
  }
}

bool isValidHexColor(const String& hexColor) {
  if (hexColor.length() != 6) return false;
  
  for (int i = 0; i < 6; i++) {
    char c = hexColor.charAt(i);
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) {
      return false;
    }
  }
  return true;
}

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      Serial.println("Device connected");
    }

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      Serial.println("Device disconnected");
    }
};

class EffectCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      String value = pCharacteristic->getValue().c_str();
      if (value.length() > 0) {
        int effectIndex = value.toInt();
        if (effectIndex >= 0 && effectIndex < MODE_COUNT) {
          ws2812fx.setMode(effectIndex);
          Serial.println("Effect changed to: " + String(effectIndex));
          
          // Stop rainbow effect when changing to other effects
          rgbState.isRainbow = false;
        } else {
          Serial.println("Invalid effect index: " + String(effectIndex));
        }
      }
    }
};

class ColorCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      String value = pCharacteristic->getValue().c_str();
      value.trim();
      
      if (value.length() >= 6) {
        // Remove # if present
        if (value.startsWith("#")) {
          value = value.substring(1);
        }
        
        if (isValidHexColor(value)) {
          // Convert hex string to color values
          long color = strtol(value.c_str(), NULL, 16);
          rgbState.r = (color >> 16) & 0xFF;
          rgbState.g = (color >> 8) & 0xFF;
          rgbState.b = color & 0xFF;
          
          ws2812fx.setColor(rgbState.r, rgbState.g, rgbState.b);
          rgbState.isRainbow = false; // Stop rainbow effect
          
          Serial.println("Color changed to: R=" + String(rgbState.r) + 
                        ", G=" + String(rgbState.g) + ", B=" + String(rgbState.b));
        } else {
          Serial.println("Invalid hex color format: " + value);
        }
      } else {
        Serial.println("Color value too short: " + value);
      }
    }
};

class RGBCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      String value = pCharacteristic->getValue().c_str();
      value.trim();
      
      if (value.equalsIgnoreCase("rainbow")) {
        rgbState.isRainbow = true;
        rgbState.hue = 0;
        Serial.println("Rainbow effect enabled");
        return;
      }
      
      // Expected format: "R,G,B" or "r:255,g:128,b:64"
      if (value.length() > 0) {
        // Parse comma-separated RGB values
        int firstComma = value.indexOf(',');
        int secondComma = value.indexOf(',', firstComma + 1);
        
        if (firstComma > 0 && secondComma > firstComma) {
          String rStr = value.substring(0, firstComma);
          String gStr = value.substring(firstComma + 1, secondComma);
          String bStr = value.substring(secondComma + 1);
          
          // Clean up strings (remove any prefixes like "r:", "g:", "b:")
          if (rStr.indexOf(':') >= 0) rStr = rStr.substring(rStr.indexOf(':') + 1);
          if (gStr.indexOf(':') >= 0) gStr = gStr.substring(gStr.indexOf(':') + 1);
          if (bStr.indexOf(':') >= 0) bStr = bStr.substring(bStr.indexOf(':') + 1);
          
          int r = rStr.toInt();
          int g = gStr.toInt();
          int b = bStr.toInt();
          
          if (r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255) {
            rgbState.r = r;
            rgbState.g = g;
            rgbState.b = b;
            rgbState.isRainbow = false;
            
            ws2812fx.setColor(rgbState.r, rgbState.g, rgbState.b);
            Serial.println("RGB changed to: R=" + String(rgbState.r) + 
                          ", G=" + String(rgbState.g) + ", B=" + String(rgbState.b));
          } else {
            Serial.println("RGB values out of range (0-255): " + value);
          }
        } else {
          Serial.println("Invalid RGB format. Expected: 'R,G,B' or 'rainbow'");
        }
      }
    }
};

class BrightnessCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      String value = pCharacteristic->getValue().c_str();
      if (value.length() > 0) {
        int brightness = value.toInt();
        if (brightness >= 0 && brightness <= 255) {
          ws2812fx.setBrightness(brightness);
          Serial.println("Brightness changed to: " + String(brightness));
        } else {
          Serial.println("Invalid brightness value: " + String(brightness) + " (must be 0-255)");
        }
      }
    }
};

class SpeedCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
      String value = pCharacteristic->getValue().c_str();
      if (value.length() > 0) {
        int speedValue = value.toInt();
        
        if (speedValue >= MIN_SPEED_VALUE && speedValue <= MAX_SPEED_VALUE) {
          uint32_t mappedSpeed = mapSpeedValue(speedValue);
          ws2812fx.setSpeed(mappedSpeed);
          Serial.println("Speed slider value: " + String(speedValue) + 
                        " -> WS2812FX speed: " + String(mappedSpeed));
        } else {
          Serial.println("Invalid speed value: " + String(speedValue) + 
                        " (must be " + String(MIN_SPEED_VALUE) + "-" + String(MAX_SPEED_VALUE) + ")");
        }
      }
    }
};

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Starting ESP32 WS2812 BLE Controller...");

  // Initialize WS2812FX first
  ws2812fx.init();
  ws2812fx.setBrightness(50);
  ws2812fx.setSpeed(mapSpeedValue(50)); // Default to middle speed
  ws2812fx.setColor(rgbState.r, rgbState.g, rgbState.b); // Default red
  ws2812fx.setMode(FX_MODE_STATIC);
  ws2812fx.start();
  Serial.println("WS2812FX initialized");

  // Initialize BLE
  BLEDevice::init("ESP32-LED-Controller");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create characteristics with READ and WRITE properties for better feedback
  pEffectCharacteristic = pService->createCharacteristic(
                      EFFECT_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE
                    );
  pEffectCharacteristic->setCallbacks(new EffectCallbacks());

  pColorCharacteristic = pService->createCharacteristic(
                      COLOR_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE
                    );
  pColorCharacteristic->setCallbacks(new ColorCallbacks());

  pRGBCharacteristic = pService->createCharacteristic(
                      RGB_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE
                    );
  pRGBCharacteristic->setCallbacks(new RGBCallbacks());

  pBrightnessCharacteristic = pService->createCharacteristic(
                      BRIGHTNESS_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE
                    );
  pBrightnessCharacteristic->setCallbacks(new BrightnessCallbacks());

  pSpeedCharacteristic = pService->createCharacteristic(
                      SPEED_CHAR_UUID,
                      BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE
                    );
  pSpeedCharacteristic->setCallbacks(new SpeedCallbacks());

  // Set initial values for characteristics
  pEffectCharacteristic->setValue("0");
  pColorCharacteristic->setValue("FF0000");
  pRGBCharacteristic->setValue("255,0,0");
  pBrightnessCharacteristic->setValue("50");
  pSpeedCharacteristic->setValue("50");

  // Start the service
  pService->start();
  Serial.println("BLE service started");

  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMinPreferred(0x12);
  BLEDevice::startAdvertising();
  
  Serial.println("BLE advertising started");
  Serial.println("Device name: ESP32-LED-Controller");
  Serial.println("Speed range: " + String(MIN_SPEED_VALUE) + "-" + String(MAX_SPEED_VALUE));
  Serial.println("RGB formats supported: 'RRGGBB' (hex), 'R,G,B' (decimal), 'rainbow'");
  Serial.println("Ready for connections!");
}

void loop() {
  // Handle LED effects
  ws2812fx.service();
  
  // Handle rainbow effect
  updateRainbowEffect();
  
  // Handle BLE disconnection
  if (!deviceConnected && oldDeviceConnected) {
    delay(500); // Give time for the connection to close
    pServer->startAdvertising(); // Restart advertising
    Serial.println("Restarting advertising");
    oldDeviceConnected = deviceConnected;
  }
  
  // Handle BLE connection
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }
  
  delay(10);
}