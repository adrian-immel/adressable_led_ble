#pragma once

#include <FastLED.h>

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
// The 38 LEDs form ONE continuous strip on a pair of c3cat cat ears
// (CCCHH c3cat), physically ordered:
//   0..15   left ear   (16 LEDs across the ear, outer -> inner)
//   16..22  headband   (7 LEDs between the two ears)
//   23..37  right ear  (15 LEDs across the ear, inner -> outer)
//
// For effects the strip is treated as two halves: the first 19 LEDs belong
// to the left ear, the last 19 to the right ear. The 7 headband LEDs sit in
// the middle of the strip (16..22) and get their own accent color.
#define LED_PIN     4
#define NUM_LEDS    38
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

#define NUM_EARS        2
#define LEDS_LEFT_EAR   16
#define LEDS_HEADBAND   7
#define LEDS_RIGHT_EAR  (NUM_LEDS - LEDS_LEFT_EAR - LEDS_HEADBAND)  // 15

#define LEFT_EAR_FIRST   0
#define LEFT_EAR_LAST    (LEFT_EAR_FIRST + LEDS_LEFT_EAR - 1)       // 15
#define HEADBAND_FIRST   (LEFT_EAR_LAST + 1)                        // 16
#define HEADBAND_LAST    (HEADBAND_FIRST + LEDS_HEADBAND - 1)       // 22
#define RIGHT_EAR_FIRST  (HEADBAND_LAST + 1)                        // 23
#define RIGHT_EAR_LAST   (RIGHT_EAR_FIRST + LEDS_RIGHT_EAR - 1)     // 37

// Half-strip split used by ear effects: first half = ear 1, second = ear 2.
#define EAR_HALF (NUM_LEDS / NUM_EARS)  // 19

// Layout helpers
inline bool isLeftEar(uint8_t led)  { return led < EAR_HALF; }
inline bool isHeadband(uint8_t led) { return led >= HEADBAND_FIRST && led <= HEADBAND_LAST; }
inline bool isRightEar(uint8_t led) { return led >= EAR_HALF; }

// 0 = left ear, 1 = headband, 2 = right ear (physical segments).
inline uint8_t segmentOf(uint8_t led) {
  if (led <= LEFT_EAR_LAST) return 0;
  if (led <= HEADBAND_LAST) return 1;
  return 2;
}

// Ear half: 0 = first 50%, 1 = second 50% (used by ear effects).
inline uint8_t earOf(uint8_t led) { return led < EAR_HALF ? 0 : 1; }

// Position within the physical segment the LED belongs to.
inline uint8_t posInSegment(uint8_t led) {
  if (led <= LEFT_EAR_LAST) return led - LEFT_EAR_FIRST;
  if (led <= HEADBAND_LAST) return led - HEADBAND_FIRST;
  return led - RIGHT_EAR_FIRST;
}

// Position within the ear half (0..EAR_HALF - 1).
inline uint8_t posInEar(uint8_t led) { return led % EAR_HALF; }

// Normalised position along the LED's segment (0..255).
inline uint8_t acrossSegment(uint8_t led) {
  const uint8_t n = segmentOf(led) == 1 ? LEDS_HEADBAND
                  : segmentOf(led) == 0 ? LEDS_LEFT_EAR
                                        : LEDS_RIGHT_EAR;
  return static_cast<uint8_t>((posInSegment(led) * 255) / (n > 1 ? n - 1 : 1));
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
constexpr uint8_t DEFAULT_BRIGHTNESS = 30;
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
