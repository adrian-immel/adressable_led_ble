#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include <string>

#include "config.h"

// Runtime state of the strip, controlled through BLE commands.
struct AnimationParams {
  uint8_t brightness = cfg::DEFAULT_BRIGHTNESS;
  uint8_t mode       = cfg::DEFAULT_MODE;
  uint8_t speed      = cfg::DEFAULT_SPEED;
  CRGB    color      = CRGB::Red;
  bool    running    = true;
};

// Self-contained LED animation engine.
// Owns the LED buffer, the animation state and the frame timing.
class AnimationEngine {
 public:
  AnimationEngine();

  // Hardware init + startup self test.
  void begin();

  // Parameter setters (all validate their input).
  void setBrightness(uint8_t value);
  void setMode(uint8_t value);
  void setColor(CRGB color);
  void setColor(uint8_t r, uint8_t g, uint8_t b);
  void setSpeed(uint8_t value);
  void setRunning(bool on);
  void clear();

  // Advance / render. Call step() every loop iteration.
  void step();

  // Status string for BLE notification.
  std::string statusString() const;

  const AnimationParams& params() const { return params_; }

 private:
  using AnimFn = void (AnimationEngine::*)();

  CRGB leds_[NUM_LEDS];
  AnimationParams params_;

  // Timing
  unsigned long lastFrameMs_ = 0;
  uint32_t tick_ = 0;

  // Shared animation state
  uint8_t hue_ = 0;
  uint8_t pos_ = 0;
  bool    toggle_ = false;
  uint8_t level_ = 0;
  bool    levelUp_ = true;
  uint8_t heat_[NUM_LEDS] = {};
  uint8_t wipeIndex_ = 0;
  uint8_t phase_ = 0;

  // Fireworks state
  struct Spark {
    int16_t x;
    int16_t vx;
    uint8_t life;
    CRGB color;
  };
  static constexpr uint8_t MAX_SPARKS = 8;
  Spark sparks_[MAX_SPARKS] = {};

  uint16_t frameIntervalMs() const;
  void resetAnimationState();
  void render();

  // --- animations -------------------------------------------------------
  void animStatic();
  void animRainbow();
  void animFade();
  void animChase();
  void animStrobe();
  void animTheater();
  void animFire();
  void animWave();
  void animSparkle();
  void animComet();
  void animBreathe();
  void animTwinkle();
  void animPolice();
  void animGradient();
  void animPartyStrobe();
  void animDisco();
  void animRave();
  void animPartyChase();
  void animRainbowChase();
  void animGradientTwinkle();
  void animColorWipe();
  void animOcean();
  void animPlasma();
  void animFireworks();
  void animEarsAlternate();
  void animEarsPulse();
  void animEarsRainbow();
  void animEarsGradient();
  void animEarsWipe();
  void animEarsChase();
  void animEarsBreathe();
  void animEarsSparkle();

  // --- helpers ----------------------------------------------------------
  static CRGB wheel(uint8_t pos);
  static CRGB randomPartyColor();
  CRGB colorAt(uint8_t offset) const;
  void  spawnSpark(int16_t x, const CRGB& color, uint8_t life);
  void  addGlow(int16_t x, const CRGB& color, uint8_t amount);
};
