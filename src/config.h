#pragma once

#include <FastLED.h>

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
// The 38 LEDs are mounted on a pair of c3cat cat ears (CCCHH c3cat).
// Each ear carries one 19-LED strip that runs across the ear from one side
// to the other (not along the tip/center): index 0..18 = left ear,
// 19..37 = right ear.
#define LED_PIN     4
#define NUM_LEDS    38
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

#define NUM_EARS     2
#define LEDS_PER_EAR (NUM_LEDS / NUM_EARS)

// Ear layout helpers
inline uint8_t earOf(uint8_t led) { return led / LEDS_PER_EAR; }
inline uint8_t posInEar(uint8_t led) { return led % LEDS_PER_EAR; }
inline bool isLeftEar(uint8_t led) { return led < LEDS_PER_EAR; }
// Position along the strip across the ear (0 = one side, 255 = other side).
inline uint8_t acrossEar(uint8_t led) {
  return static_cast<uint8_t>((posInEar(led) * 255) / (LEDS_PER_EAR - 1));
}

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
  // Cat-ear specific
  MODE_EARS_ALTERNATE = 24,
  MODE_EARS_PULSE = 25,
  MODE_COUNT = 26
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
