#ifndef MAIN_H
#define MAIN_H

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <FastLED.h>
#include <string>

// LED Strip Configuration
#define LED_PIN 5
#define NUM_LEDS 38
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

// BLE Configuration
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define CHARACTERISTIC_UUID "87654321-4321-4321-4321-cba987654321"
#define DEVICE_NAME         "ESP32-LED-Controller"

// Animation modes
enum AnimationMode {
  MODE_STATIC = 0,
  MODE_RAINBOW = 1,
  MODE_FADE = 2,
  MODE_CHASE = 3,
  MODE_STROBE = 4,
  MODE_THEATER = 5,
  MODE_FIRE = 6,
  MODE_WAVE = 7,
  MODE_SPARKLE = 8,
  MODE_COMET = 9,
  MODE_BREATHE = 10,
  MODE_TWINKLE = 11,
  MODE_POLICE = 12,
  MODE_GRADIENT = 13,
  MODE_PARTY_STROBE = 14,
  MODE_DISCO = 15,
  MODE_RAVE = 16,
  MODE_PARTY_CHASE = 17,
  MODE_RAINBOW_CHASE = 18,
  MODE_GRADIENT_TWINKLE = 19,
  MODE_COUNT = 20  // Total number of modes
};


// Animation parameters
struct AnimationParams {
  uint8_t brightness;
  uint8_t mode;
  CRGB color;
  uint8_t speed;
  bool running;
};

// Global variables
extern CRGB leds[NUM_LEDS];
extern BLEServer* pServer;
extern BLECharacteristic* pCharacteristic;
extern bool deviceConnected;
extern bool oldDeviceConnected;
extern AnimationParams animParams;

// BLE Callback Classes
class MyServerCallbacks: public BLEServerCallbacks {
  public:
    void onConnect(BLEServer* pServer) override;
    void onDisconnect(BLEServer* pServer) override;
};

class MyCallbacks: public BLECharacteristicCallbacks {
  public:
    void onWrite(BLECharacteristic *pCharacteristic) override;
};

// Function declarations
void setupBLE();
void setupLEDs();
void parseCommand(std::string command);
void parseColor(std::string colorStr);
void runAnimation();
void sendStatus();
void testLEDStrip();

// Animation functions
void animateStatic();
void animateRainbow();
void animateFade();
void animateChase();
void animateStrobe();
void animateTheater();
void animateFire();
void animateWave();
void animateSparkle();
void animateComet();
void animateBreathe();
void animateTwinkle();
void animatePolice();
void animateGradient();
void animatePartyStrobe();
void animateDisco();
void animateRave();
void animatePartyChase();
void animateRainbowChase();
void animateGradientTwinkle();



// Utility functions
void clearLEDs();
void setBrightness(uint8_t brightness);
void setColor(uint8_t r, uint8_t g, uint8_t b);
void setMode(uint8_t mode);
void setSpeed(uint8_t speed);
void turnOn();
void turnOff();
CRGB getRandomPartyColor();
CRGB wheel(uint8_t pos);

// Command constants
const char* const CMD_ON = "ON";
const char* const CMD_OFF = "OFF";
const char* const CMD_CLEAR = "CLEAR";
const char* const CMD_COLOR = "COLOR:";
const char* const CMD_BRIGHTNESS = "BRIGHTNESS:";
const char* const CMD_MODE = "MODE:";
const char* const CMD_SPEED = "SPEED:";
const char* const CMD_STATUS = "STATUS";

// Default values
const uint8_t DEFAULT_BRIGHTNESS = 50;
const uint8_t DEFAULT_MODE = MODE_STATIC;
const CRGB DEFAULT_COLOR = CRGB::Red;
const uint8_t DEFAULT_SPEED = 50;
const uint8_t MIN_SPEED = 1;
const uint8_t MAX_SPEED = 100;
const uint8_t MIN_BRIGHTNESS = 0;
const uint8_t MAX_BRIGHTNESS = 255;

#endif // ESP32_LED_CONTROLLER_H