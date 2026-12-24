#pragma once

#include <FastLED.h>

// ---------------------------------------------------------------------------
// Hardware
// ---------------------------------------------------------------------------
// The 38 LEDs form ONE continuous strip on a pair of c3cat cat ears
// (CCCHH c3cat) — glued along the top of the headband and over the outer
// perimeter of both ears from one side to the other:
//   0..15   left ear   (16 LEDs around the left ear: outer base -> tip -> inner base)
//   16..22  headband   (7 LEDs along the headband between the two ears)
//   23..37  right ear  (15 LEDs around the right ear: inner base -> tip -> outer base)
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

// Layout helpers
inline bool isLeftEar(uint8_t led)  { return led <= LEFT_EAR_LAST; }
inline bool isHeadband(uint8_t led) { return led >= HEADBAND_FIRST && led <= HEADBAND_LAST; }
inline bool isRightEar(uint8_t led) { return led >= RIGHT_EAR_FIRST; }

// Cat-ear effects split the strip simply in the middle: the first 19 LEDs
// (left ear + its half of the headband) belong to the left ear, the last 19
// (other half of the headband + right ear) to the right ear. No LED is
// treated as "extra".
#define EAR_LED_COUNT (NUM_LEDS / 2)  // 19

// 0 = left half, 1 = right half.
inline uint8_t earHalfOf(uint8_t led) { return led < EAR_LED_COUNT ? 0 : 1; }

// Position within the LED's ear half (0..EAR_LED_COUNT-1).
inline uint8_t posInEarHalf(uint8_t led) {
  return led < EAR_LED_COUNT ? led : static_cast<uint8_t>(led - EAR_LED_COUNT);
}

// Normalised position across the ear half (0..255).
inline uint8_t acrossEarHalf(uint8_t led) {
  return static_cast<uint8_t>((posInEarHalf(led) * 255) / (EAR_LED_COUNT - 1));
}

// 0 = left ear, 1 = headband, 2 = right ear.
inline uint8_t segmentOf(uint8_t led) {
  if (led <= LEFT_EAR_LAST) return 0;
  if (led <= HEADBAND_LAST) return 1;
  return 2;
}

// Position within the segment the LED belongs to (0..segment length - 1).
inline uint8_t posInSegment(uint8_t led) {
  if (led <= LEFT_EAR_LAST) return led - LEFT_EAR_FIRST;
  if (led <= HEADBAND_LAST) return led - HEADBAND_FIRST;
  return led - RIGHT_EAR_FIRST;
}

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
  MODE_EARS_RAINBOW = 26,
  MODE_EARS_GRADIENT = 27,
  MODE_EARS_WIPE = 28,
  MODE_EARS_CHASE = 29,
  MODE_EARS_BREATHE = 30,
  MODE_EARS_SPARKLE = 31,
  MODE_COUNT = 32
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
constexpr uint16_t FRAME_MS_SLOW = 170;
constexpr uint16_t FRAME_MS_FAST = 6;

// Flashing effects (strobe, police, party strobe, disco, rave) use a
// slower cadence than the smooth effects, but still stay lively at speed 1.
constexpr uint16_t FLASH_MS_SLOW = 420;
constexpr uint16_t FLASH_MS_FAST = 45;
}  // namespace cfg
