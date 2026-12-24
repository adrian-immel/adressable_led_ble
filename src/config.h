#pragma once

#include <FastLED.h>

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
#define LED_PIN     5
#define NUM_LEDS    38
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

// ---------------------------------------------------------------------------
// BLE
// ---------------------------------------------------------------------------
namespace cfg {
constexpr const char* DEVICE_NAME         = "ESP32-LED-Controller";
constexpr const char* SERVICE_UUID        = "12345678-1234-1234-1234-123456789abc";
constexpr const char* CHARACTERISTIC_UUID = "87654321-4321-4321-4321-cba987654321";
constexpr uint16_t    BLE_MTU             = 185;
}  // namespace cfg

// ---------------------------------------------------------------------------
// Animation modes (IDs are part of the BLE protocol - keep stable!)
// ---------------------------------------------------------------------------
enum AnimationMode : uint8_t {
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
  // New in v2
  MODE_COLOR_WIPE = 20,
  MODE_OCEAN = 21,
  MODE_PLASMA = 22,
  MODE_FIREWORKS = 23,
  MODE_COUNT = 24
};

// ---------------------------------------------------------------------------
// Limits and defaults
// ---------------------------------------------------------------------------
namespace cfg {
constexpr uint8_t DEFAULT_BRIGHTNESS = 50;
constexpr uint8_t DEFAULT_MODE       = MODE_STATIC;
constexpr uint8_t DEFAULT_SPEED      = 50;
constexpr uint8_t MIN_SPEED          = 1;
constexpr uint8_t MAX_SPEED          = 100;
constexpr uint8_t MIN_BRIGHTNESS     = 0;
constexpr uint8_t MAX_BRIGHTNESS     = 255;

// Frame interval in ms for speed 1..100 (slower -> larger interval)
constexpr uint16_t FRAME_MS_SLOW = 140;
constexpr uint16_t FRAME_MS_FAST = 8;
}  // namespace cfg
