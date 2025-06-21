#include "main.h"

// Global variable definitions
CRGB leds[NUM_LEDS];
BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;
bool oldDeviceConnected = false;
AnimationParams animParams = {DEFAULT_BRIGHTNESS, DEFAULT_MODE, DEFAULT_COLOR, DEFAULT_SPEED, false};

// Animation state variables
static unsigned long lastUpdate = 0;
static uint8_t hue = 0;
static uint8_t pos = 0;
static bool fadeDirection = true;
static uint8_t fadeValue = 0;
static bool strobeState = false;
static uint8_t breathePhase = 0;
static uint8_t cometPos = 0;
static uint8_t fireHeat[NUM_LEDS];
static bool policeToggle = false;
static uint8_t waveCenter = NUM_LEDS / 2;
static int8_t waveDirection = 1;
static uint8_t partyColorIndex = 0;
static CRGB partyColors[6] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow, CRGB::Magenta, CRGB::Cyan};
static uint8_t discoPos = 0;
static uint8_t rainbowChasePos = 0;
static uint8_t gradientBase = 0;


// BLE Server Callbacks Implementation
void MyServerCallbacks::onConnect(BLEServer* pServer) {
  deviceConnected = true;
  Serial.println("BLE Client Connected");
}

void MyServerCallbacks::onDisconnect(BLEServer* pServer) {
  deviceConnected = false;
  Serial.println("BLE Client Disconnected");
}

// BLE Characteristic Callbacks Implementation
void MyCallbacks::onWrite(BLECharacteristic *pCharacteristic) {
  std::string rxValue = pCharacteristic->getValue();

  if (rxValue.length() > 0) {
    Serial.print("Received Value: ");
    for (int i = 0; i < rxValue.length(); i++) {
      Serial.print(rxValue[i]);
    }
    Serial.println();

    // Parse commands
    parseCommand(rxValue);
  }
}

void parseCommand(std::string command) {
  if (command.substr(0, strlen(CMD_COLOR)) == CMD_COLOR) {
    parseColor(command.substr(strlen(CMD_COLOR)));
  }
  else if (command.substr(0, strlen(CMD_BRIGHTNESS)) == CMD_BRIGHTNESS) {
    uint8_t brightness = std::stoi(command.substr(strlen(CMD_BRIGHTNESS)));
    setBrightness(brightness);
  }
  else if (command.substr(0, strlen(CMD_MODE)) == CMD_MODE) {
    uint8_t mode = std::stoi(command.substr(strlen(CMD_MODE)));
    setMode(mode);
  }
  else if (command.substr(0, strlen(CMD_SPEED)) == CMD_SPEED) {
    uint8_t speed = std::stoi(command.substr(strlen(CMD_SPEED)));
    setSpeed(speed);
  }
  else if (command == CMD_ON) {
    turnOn();
  }
  else if (command == CMD_OFF) {
    turnOff();
  }
  else if (command == CMD_CLEAR) {
    clearLEDs();
  }
  else if (command == CMD_STATUS) {
    sendStatus();
  }
}

void parseColor(std::string colorStr) {
  // Parse R,G,B format
  size_t pos1 = colorStr.find(',');
  size_t pos2 = colorStr.find(',', pos1 + 1);

  if (pos1 != std::string::npos && pos2 != std::string::npos) {
    uint8_t r = std::stoi(colorStr.substr(0, pos1));
    uint8_t g = std::stoi(colorStr.substr(pos1 + 1, pos2 - pos1 - 1));
    uint8_t b = std::stoi(colorStr.substr(pos2 + 1));

    setColor(r, g, b);
  }
}

void setupLEDs() {
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(animParams.brightness);

  // Initialize fire heat array
  for (int i = 0; i < NUM_LEDS; i++) {
    fireHeat[i] = 0;
  }

  testLEDStrip();
}

void setupBLE() {
  // Create the BLE Device
  BLEDevice::init(DEVICE_NAME);

  // Create the BLE Server
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  // Create the BLE Service
  BLEService *pService = pServer->createService(SERVICE_UUID);

  // Create a BLE Characteristic
  pCharacteristic = pService->createCharacteristic(
                      CHARACTERISTIC_UUID,
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_WRITE  |
                      BLECharacteristic::PROPERTY_NOTIFY |
                      BLECharacteristic::PROPERTY_INDICATE
                    );

  pCharacteristic->setCallbacks(new MyCallbacks());
  pCharacteristic->addDescriptor(new BLE2902());

  // Start the service
  pService->start();

  // Start advertising
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(false);
  pAdvertising->setMinPreferred(0x0);
  BLEDevice::startAdvertising();
}

void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP32 WS2812 BLE Controller...");

  // Initialize FastLED
  setupLEDs();

  // Initialize BLE
  setupBLE();

  Serial.println("Waiting for BLE client connection...");
  Serial.printf("Device name: %s\n", DEVICE_NAME);
  Serial.println("Commands:");
  Serial.println("  ON - Turn on LED strip");
  Serial.println("  OFF - Turn off LED strip");
  Serial.println("  COLOR:255,0,0 - Set color (R,G,B)");
  Serial.println("  BRIGHTNESS:100 - Set brightness (0-255)");
  Serial.println("  MODE:1 - Set animation mode (0-17)");
  Serial.println("  SPEED:50 - Set animation speed (1-100)");
  Serial.println("  CLEAR - Clear all LEDs");
  Serial.println("  STATUS - Get current status");
}

void loop() {
  // Handle BLE connection status
  if (!deviceConnected && oldDeviceConnected) {
    delay(500); // Give time for bluetooth stack to get ready
    pServer->startAdvertising(); // Restart advertising
    Serial.println("Start advertising");
    oldDeviceConnected = deviceConnected;
  }

  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }

  // Run animations if enabled
  if (animParams.running) {
    runAnimation();
  }

  delay(20);
}

void runAnimation() {
  unsigned long currentTime = millis();
  unsigned long interval = map(animParams.speed, MIN_SPEED, MAX_SPEED, 200, 10);

  if (currentTime - lastUpdate > interval) {
    lastUpdate = currentTime;

    switch (animParams.mode) {
    case MODE_STATIC:
      animateStatic();
      break;
    case MODE_RAINBOW:
      animateRainbow();
      break;
    case MODE_FADE:
      animateFade();
      break;
    case MODE_CHASE:
      animateChase();
      break;
    case MODE_STROBE:
      animateStrobe();
      break;
    case MODE_THEATER:
      animateTheater();
      break;
    case MODE_FIRE:
      animateFire();
      break;
    case MODE_WAVE:
      animateWave();
      break;
    case MODE_SPARKLE:
      animateSparkle();
      break;
    case MODE_COMET:
      animateComet();
      break;
    case MODE_BREATHE:
      animateBreathe();
      break;
    case MODE_TWINKLE:
      animateTwinkle();
      break;
    case MODE_POLICE:
      animatePolice();
      break;
    case MODE_GRADIENT:
      animateGradient();
      break;
    case MODE_PARTY_STROBE:
      animatePartyStrobe();
      break;
    case MODE_DISCO:
      animateDisco();
      break;
    case MODE_RAVE:
      animateRave();
      break;
    case MODE_PARTY_CHASE:
      animatePartyChase();
      break;
    case MODE_RAINBOW_CHASE:
      animateRainbowChase();
      break;
    case MODE_GRADIENT_TWINKLE:
      animateGradientTwinkle();
      break;
    }

    if (animParams.mode != MODE_FADE && animParams.mode != MODE_BREATHE) {
      FastLED.setBrightness(animParams.brightness);
    }
    FastLED.show();
  }
}


// Utility functions for party effects
CRGB getRandomPartyColor() {
  CRGB partyColors[] = {
    CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow,
    CRGB::Magenta, CRGB::Cyan, CRGB::Orange, CRGB::Purple,
    CRGB::Pink, CRGB::Lime, CRGB::Aqua, CRGB::Fuchsia
  };
  return partyColors[random8(12)];
}

CRGB wheel(uint8_t pos) {
  pos = 255 - pos;
  if (pos < 85) {
    return CRGB(255 - pos * 3, 0, pos * 3);
  }
  if (pos < 170) {
    pos -= 85;
    return CRGB(0, pos * 3, 255 - pos * 3);
  }
  pos -= 170;
  return CRGB(pos * 3, 255 - pos * 3, 0);
}

// Enhanced Animation implementations
void animateStatic() {
  fill_solid(leds, NUM_LEDS, animParams.color);
}

void animateRainbow() {
  fill_rainbow(leds, NUM_LEDS, hue, 7);
  hue += 3;
}

void animateFade() {
  if (fadeDirection) {
    fadeValue += 5;
    if (fadeValue >= 255) {
      fadeValue = 255;
      fadeDirection = false;
    }
  } else {
    fadeValue -= 5;
    if (fadeValue <= 0) {
      fadeValue = 0;
      fadeDirection = true;
    }
  }
  fill_solid(leds, NUM_LEDS, animParams.color);
  FastLED.setBrightness(fadeValue);
}

void animateChase() {
  FastLED.clear();
  for (int i = 0; i < 3; i++) {
    if (pos + i < NUM_LEDS) {
      leds[pos + i] = animParams.color;
    }
  }
  pos++;
  if (pos >= NUM_LEDS) pos = 0;
}

void animateStrobe() {
  if (strobeState) {
    fill_solid(leds, NUM_LEDS, animParams.color);
  } else {
    FastLED.clear();
  }
  strobeState = !strobeState;
}

void animateTheater() {
  FastLED.clear();
  for (int i = pos; i < NUM_LEDS; i += 3) {
    leds[i] = animParams.color;
  }
  pos++;
  if (pos >= 3) pos = 0;
}

void animateFire() {
  // Cool down every cell
  for (int i = 0; i < NUM_LEDS; i++) {
    fireHeat[i] = qsub8(fireHeat[i], random8(0, ((55 * 10) / NUM_LEDS) + 2));
  }

  // Heat from each cell drifts 'up' and diffuses
  for (int k = NUM_LEDS - 1; k >= 2; k--) {
    fireHeat[k] = (fireHeat[k - 1] + fireHeat[k - 2] + fireHeat[k - 2]) / 3;
  }

  // Randomly ignite new 'sparks' at the bottom
  if (random8() < 120) {
    int y = random8(7);
    fireHeat[y] = qadd8(fireHeat[y], random8(160, 255));
  }

  // Map from heat cells to LED colors
  for (int j = 0; j < NUM_LEDS; j++) {
    CRGB color = HeatColor(fireHeat[j]);
    leds[j] = color;
  }
}

void animateWave() {
  // Enhanced wave with RGB colors
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t brightness = beatsin8(30, 0, 255, 0, i * 10);
    CRGB waveColor = wheel((i * 256 / NUM_LEDS + hue) & 255);
    leds[i] = waveColor;
    leds[i].nscale8(brightness);
  }
  hue += 2;
}

void animateSparkle() {
  // Party sparkle with multiple random colors
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i].fadeToBlackBy(30);
  }

  // Add multiple random sparkles
  for (int sparkles = 0; sparkles < 3; sparkles++) {
    if (random8() < 100) {
      int pos = random16(NUM_LEDS);
      leds[pos] = getRandomPartyColor();
    }
  }
}

void animateComet() {
  // Rainbow comet
  for (int i = 0; i < NUM_LEDS; i++) {
    leds[i].fadeToBlackBy(40);
  }

  // Draw rainbow comet
  CRGB cometColor = wheel(hue);
  leds[cometPos] = cometColor;
  if (cometPos > 0) {
    leds[cometPos - 1] = cometColor;
    leds[cometPos - 1].nscale8(128);
  }
  if (cometPos > 1) {
    leds[cometPos - 2] = cometColor;
    leds[cometPos - 2].nscale8(64);
  }

  cometPos++;
  if (cometPos >= NUM_LEDS + 3) cometPos = 0;
  hue += 3;
}

void animateBreathe() {
  uint8_t breath = beatsin8(15, 0, 255);
  fill_solid(leds, NUM_LEDS, animParams.color);
  FastLED.setBrightness(breath);
}

void animateTwinkle() {
  // RGB twinkle with multiple colors
  for (int i = 0; i < NUM_LEDS; i++) {
    if (random8() < 15) {
      leds[i] = getRandomPartyColor();
    } else if (random8() < 80) {
      leds[i].fadeToBlackBy(60);
    }
  }
}

void animatePolice() {
  FastLED.clear();

  if (policeToggle) {
    // Red side
    for (int i = 0; i < NUM_LEDS / 2; i++) {
      leds[i] = CRGB::Red;
    }
  } else {
    // Blue side
    for (int i = NUM_LEDS / 2; i < NUM_LEDS; i++) {
      leds[i] = CRGB::Blue;
    }
  }
  policeToggle = !policeToggle;
}

void animateGradient() {
  // Create rainbow gradient that shifts
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t pixelHue = hue + (i * 256 / NUM_LEDS);
    leds[i] = CHSV(pixelHue, 255, 255);
  }
  hue += 2;
}

// New Party Effects
void animatePartyStrobe() {
  // Multi-color strobe effect
  if (strobeState) {
    CRGB strobeColor = getRandomPartyColor();
    fill_solid(leds, NUM_LEDS, strobeColor);
  } else {
    FastLED.clear();
  }
  strobeState = !strobeState;
}

void animateDisco() {
  // Disco ball effect with segments
  FastLED.clear();

  for (int i = 0; i < NUM_LEDS; i += 4) {
    CRGB discoColor = getRandomPartyColor();
    for (int j = 0; j < 4 && (i + j) < NUM_LEDS; j++) {
      if ((discoPos + i) % 8 < 4) {
        leds[i + j] = discoColor;
      }
    }
  }
  discoPos++;
}

void animateRave() {
  // Fast changing random colors across the strip
  for (int i = 0; i < NUM_LEDS; i++) {
    if (random8() < 150) {
      leds[i] = getRandomPartyColor();
    } else {
      leds[i].fadeToBlackBy(100);
    }
  }
}

void animatePartyChase() {
  // Multi-color chase effect
  FastLED.clear();

  CRGB chaseColors[4] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow};

  for (int i = 0; i < 4; i++) {
    int ledPos = (pos + i * (NUM_LEDS / 4)) % NUM_LEDS;
    for (int j = 0; j < 3; j++) {
      if (ledPos + j < NUM_LEDS) {
        leds[ledPos + j] = chaseColors[i];
      }
    }
  }
  pos++;
  if (pos >= NUM_LEDS) pos = 0;
}
// New Enhanced Effects
void animateRainbowChase() {
  // Multi-color rainbow chase effect
  FastLED.clear();

  // Create 6 different colored chasers
  CRGB chaseColors[6];
  for (int i = 0; i < 6; i++) {
    chaseColors[i] = wheel((hue + i * 43) & 255); // Spread colors evenly around color wheel
  }

  // Each chaser has 4 LEDs and they're spaced evenly
  int chaseLength = 4;
  int chaseSpacing = NUM_LEDS / 6;

  for (int chase = 0; chase < 6; chase++) {
    int startPos = (rainbowChasePos + chase * chaseSpacing) % NUM_LEDS;

    for (int i = 0; i < chaseLength; i++) {
      int ledPos = (startPos + i) % NUM_LEDS;

      // Create trailing effect
      uint8_t brightness = 255 - (i * 60); // Fade the tail
      CRGB color = chaseColors[chase];
      color.nscale8(brightness);

      leds[ledPos] = color;
    }
  }

  rainbowChasePos++;
  if (rainbowChasePos >= NUM_LEDS) rainbowChasePos = 0;

  hue += 1; // Slowly shift all colors
}

void animateGradientTwinkle() {
  // Create a shifting RGB gradient background
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t pixelHue = gradientBase + (i * 256 / NUM_LEDS);
    CRGB gradientColor = wheel(pixelHue);

    // Dim the gradient for background effect
    gradientColor.nscale8(80);
    leds[i] = gradientColor;
  }

  // Add bright white twinkles on top
  for (int i = 0; i < NUM_LEDS; i++) {
    if (random8() < 8) { // Low probability for dramatic effect
      leds[i] = CRGB::White; // Bright white twinkle
    } else if (random8() < 20) {
      // Add some colored sparkles too
      leds[i] = wheel(random8());
    }
  }

  // Existing twinkles fade out slowly
  for (int i = 0; i < NUM_LEDS; i++) {
    // Only fade if it's close to white (our twinkles)
    if (leds[i].r > 200 && leds[i].g > 200 && leds[i].b > 200) {
      leds[i].fadeToBlackBy(25);
    } else if (leds[i].r > 150 || leds[i].g > 150 || leds[i].b > 150) {
      // Fade colored sparkles faster
      leds[i].fadeToBlackBy(40);
    }
  }

  gradientBase += 2; // Shift the gradient
}

// Utility function implementations
void clearLEDs() {
  FastLED.clear();
  FastLED.show();
  Serial.println("LED Strip Cleared");
}

void setBrightness(uint8_t brightness) {
  animParams.brightness = constrain(brightness, MIN_BRIGHTNESS, MAX_BRIGHTNESS);
  FastLED.setBrightness(animParams.brightness);
  Serial.printf("Brightness set to: %d\n", animParams.brightness);
}

void setColor(uint8_t r, uint8_t g, uint8_t b) {
  animParams.color = CRGB(r, g, b);
  Serial.printf("Color set to: R=%d, G=%d, B=%d\n", r, g, b);
}

void setMode(uint8_t mode) {
  animParams.mode = constrain(mode, 0, MODE_COUNT - 1);
  Serial.printf("Mode set to: %d\n", animParams.mode);
}

void setSpeed(uint8_t speed) {
  animParams.speed = constrain(speed, MIN_SPEED, MAX_SPEED);
  Serial.printf("Speed set to: %d\n", animParams.speed);
}

void turnOn() {
  animParams.running = true;
  Serial.println("LED Strip ON");
}

void turnOff() {
  animParams.running = false;
  FastLED.clear();
  FastLED.show();
  Serial.println("LED Strip OFF");
}

void testLEDStrip() {
  // Test sequence
  fill_solid(leds, NUM_LEDS, CRGB::Red);
  FastLED.show();
  delay(500);
  fill_solid(leds, NUM_LEDS, CRGB::Green);
  FastLED.show();
  delay(500);
  fill_solid(leds, NUM_LEDS, CRGB::Blue);
  FastLED.show();
  delay(500);
  FastLED.clear();
  FastLED.show();
}

// Helper function to send status back to BLE client
void sendStatus() {
  if (deviceConnected) {
    String status = "MODE:" + String(animParams.mode) + 
                   ",BRIGHTNESS:" + String(animParams.brightness) +
                   ",SPEED:" + String(animParams.speed) +
                   ",STATE:" + (animParams.running ? "ON" : "OFF") +
                   ",COLOR:" + String(animParams.color.r) + "," + 
                   String(animParams.color.g) + "," + String(animParams.color.b);
    pCharacteristic->setValue(status.c_str());
    pCharacteristic->notify();
    Serial.println("Status sent: " + status);
  }
}