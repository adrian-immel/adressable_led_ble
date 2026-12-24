#include "animations.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
// Bright, saturated palette used by the party / sparkle effects.
const CRGB kPartyPalette[] = {
    CRGB::Red,    CRGB::Orange,  CRGB::Yellow, CRGB::Lime,
    CRGB::Green,  CRGB::Aqua,    CRGB::Cyan,   CRGB::Blue,
    CRGB::Purple, CRGB::Magenta, CRGB::Pink,   CRGB::White,
};
constexpr uint8_t kPartyPaletteSize =
    sizeof(kPartyPalette) / sizeof(kPartyPalette[0]);
}  // namespace

AnimationEngine::AnimationEngine() = default;

void AnimationEngine::begin() {
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds_, NUM_LEDS)
      .setCorrection(TypicalLEDStrip);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 1500);
  FastLED.setBrightness(params_.brightness);
  FastLED.clear(true);

  // Startup self test: quick red / green / blue sweep.
  const CRGB testColors[] = {CRGB::Red, CRGB::Green, CRGB::Blue};
  for (const CRGB& c : testColors) {
    fill_solid(leds_, NUM_LEDS, c);
    FastLED.show();
    delay(250);
  }
  FastLED.clear(true);
  lastFrameMs_ = millis();
}

// ---------------------------------------------------------------------------
// Parameter control
// ---------------------------------------------------------------------------
void AnimationEngine::setBrightness(uint8_t value) {
  params_.brightness =
      constrain(value, cfg::MIN_BRIGHTNESS, cfg::MAX_BRIGHTNESS);
  FastLED.setBrightness(params_.brightness);
}

void AnimationEngine::setMode(uint8_t value) {
  value = constrain(value, 0, MODE_COUNT - 1);
  if (params_.mode == value) return;
  params_.mode = value;
  resetAnimationState();
}

void AnimationEngine::setColor(CRGB color) { params_.color = color; }

void AnimationEngine::setColor(uint8_t r, uint8_t g, uint8_t b) {
  params_.color = CRGB(r, g, b);
}

void AnimationEngine::setSpeed(uint8_t value) {
  params_.speed = constrain(value, cfg::MIN_SPEED, cfg::MAX_SPEED);
}

void AnimationEngine::setRunning(bool on) {
  params_.running = on;
  if (!on) {
    FastLED.clear(true);
  } else {
    lastFrameMs_ = millis();
  }
}

void AnimationEngine::clear() { FastLED.clear(true); }

void AnimationEngine::resetAnimationState() {
  pos_ = 0;
  toggle_ = false;
  level_ = 0;
  levelUp_ = true;
  wipeIndex_ = 0;
  phase_ = 0;
  for (uint8_t i = 0; i < NUM_LEDS; ++i) heat_[i] = 0;
  for (Spark& s : sparks_) s = Spark{0, 0, 0, CRGB::Black};
  FastLED.clear();
  lastFrameMs_ = millis();
}

namespace {
bool isFlashingMode(uint8_t mode) {
  switch (mode) {
    case MODE_STROBE:
    case MODE_POLICE:
    case MODE_PARTY_STROBE:
    case MODE_DISCO:
    case MODE_RAVE:
      return true;
    default:
      return false;
  }
}
}  // namespace

uint16_t AnimationEngine::frameIntervalMs() const {
  // speed 1 -> slow, speed 100 -> fast (linear interpolation).
  // Flashing effects use a separate, much slower range.
  const bool flash = isFlashingMode(params_.mode);
  const uint32_t slow = flash ? cfg::FLASH_MS_SLOW : cfg::FRAME_MS_SLOW;
  const uint32_t fast = flash ? cfg::FLASH_MS_FAST : cfg::FRAME_MS_FAST;
  const uint32_t span = slow - fast;
  const uint32_t speed = constrain(params_.speed, cfg::MIN_SPEED, cfg::MAX_SPEED);
  const uint32_t t = ((speed - cfg::MIN_SPEED) * span) /
                     (cfg::MAX_SPEED - cfg::MIN_SPEED);
  return static_cast<uint16_t>(slow - t);
}

// ---------------------------------------------------------------------------
// Main loop hook
// ---------------------------------------------------------------------------
void AnimationEngine::step() {
  if (!params_.running) return;

  const unsigned long now = millis();
  if (now - lastFrameMs_ < frameIntervalMs()) return;
  lastFrameMs_ = now;
  ++tick_;

  using Fn = void (AnimationEngine::*)();
  static const Fn kAnimations[MODE_COUNT] = {
      &AnimationEngine::animStatic,
      &AnimationEngine::animRainbow,
      &AnimationEngine::animFade,
      &AnimationEngine::animChase,
      &AnimationEngine::animStrobe,
      &AnimationEngine::animTheater,
      &AnimationEngine::animFire,
      &AnimationEngine::animWave,
      &AnimationEngine::animSparkle,
      &AnimationEngine::animComet,
      &AnimationEngine::animBreathe,
      &AnimationEngine::animTwinkle,
      &AnimationEngine::animPolice,
      &AnimationEngine::animGradient,
      &AnimationEngine::animPartyStrobe,
      &AnimationEngine::animDisco,
      &AnimationEngine::animRave,
      &AnimationEngine::animPartyChase,
      &AnimationEngine::animRainbowChase,
      &AnimationEngine::animGradientTwinkle,
      &AnimationEngine::animColorWipe,
      &AnimationEngine::animOcean,
      &AnimationEngine::animPlasma,
      &AnimationEngine::animFireworks,
      &AnimationEngine::animEarsAlternate,
      &AnimationEngine::animEarsPulse,
      &AnimationEngine::animEarsRainbow,
      &AnimationEngine::animEarsGradient,
      &AnimationEngine::animEarsWipe,
      &AnimationEngine::animEarsChase,
      &AnimationEngine::animEarsBreathe,
      &AnimationEngine::animEarsSparkle,
  };

  if (params_.mode < MODE_COUNT) {
    (this->*kAnimations[params_.mode])();
  }
  render();
}

void AnimationEngine::render() {
  // The fade/breathe effects drive their own master brightness, so restore
  // the user brightness for all other modes.
  if (params_.mode != MODE_FADE && params_.mode != MODE_BREATHE) {
    FastLED.setBrightness(params_.brightness);
  }
  FastLED.show();
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
CRGB AnimationEngine::wheel(uint8_t pos) {
  pos = 255 - pos;
  if (pos < 85) return CRGB(255 - pos * 3, 0, pos * 3);
  if (pos < 170) {
    pos -= 85;
    return CRGB(0, pos * 3, 255 - pos * 3);
  }
  pos -= 170;
  return CRGB(pos * 3, 255 - pos * 3, 0);
}

CRGB AnimationEngine::randomPartyColor() {
  return kPartyPalette[random8(kPartyPaletteSize)];
}

CRGB AnimationEngine::colorAt(uint8_t offset) const {
  return wheel(static_cast<uint8_t>(hue_ + offset));
}

void AnimationEngine::spawnSpark(int16_t x, const CRGB& color, uint8_t life) {
  for (Spark& s : sparks_) {
    if (s.life == 0) {
      s.x = x;
      s.vx = static_cast<int16_t>(random(-40, 41));
      s.life = life;
      s.color = color;
      return;
    }
  }
}

void AnimationEngine::addGlow(int16_t x, const CRGB& color, uint8_t amount) {
  if (x < 0 || x >= NUM_LEDS) return;
  leds_[x] = blend(leds_[x], color, amount);
}

// ---------------------------------------------------------------------------
// Classic effects
// ---------------------------------------------------------------------------
void AnimationEngine::animStatic() { fill_solid(leds_, NUM_LEDS, params_.color); }

void AnimationEngine::animRainbow() {
  fill_rainbow(leds_, NUM_LEDS, hue_, 7);
  hue_ += 3;
}

void AnimationEngine::animFade() {
  constexpr uint8_t kStep = 5;
  if (levelUp_) {
    level_ = (level_ > 255 - kStep) ? 255 : level_ + kStep;
    if (level_ == 255) levelUp_ = false;
  } else {
    level_ = (level_ < kStep) ? 0 : level_ - kStep;
    if (level_ == 0) levelUp_ = true;
  }
  fill_solid(leds_, NUM_LEDS, params_.color);
  FastLED.setBrightness(scale8(level_, params_.brightness));
}

void AnimationEngine::animChase() {
  FastLED.clear();
  for (uint8_t i = 0; i < 3; ++i) {
    const uint8_t idx = (pos_ + i) % NUM_LEDS;
    leds_[idx] = params_.color;
    leds_[idx].nscale8(255 - i * 60);
  }
  pos_ = (pos_ + 1) % NUM_LEDS;
}

void AnimationEngine::animStrobe() {
  if (toggle_) {
    fill_solid(leds_, NUM_LEDS, params_.color);
  } else {
    FastLED.clear();
  }
  toggle_ = !toggle_;
}

void AnimationEngine::animTheater() {
  FastLED.clear();
  for (uint8_t i = pos_; i < NUM_LEDS; i += 3) {
    leds_[i] = params_.color;
  }
  pos_ = (pos_ + 1) % 3;
}

void AnimationEngine::animFire() {
  // Cool down every cell.
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    heat_[i] = qsub8(heat_[i], random8(0, ((55 * 10) / NUM_LEDS) + 2));
  }
  // Heat drifts "up" and diffuses.
  for (int k = NUM_LEDS - 1; k >= 2; --k) {
    heat_[k] = (heat_[k - 1] + heat_[k - 2] + heat_[k - 2]) / 3;
  }
  // Randomly ignite new sparks at the base.
  if (random8() < 120) {
    const uint8_t y = random8(7);
    heat_[y] = qadd8(heat_[y], random8(160, 255));
  }
  for (uint8_t j = 0; j < NUM_LEDS; ++j) {
    leds_[j] = HeatColor(heat_[j]);
  }
}

void AnimationEngine::animWave() {
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    const uint8_t b = beatsin8(30, 0, 255, 0, i * 10);
    leds_[i] = colorAt(i * 256 / NUM_LEDS);
    leds_[i].nscale8(b);
  }
  hue_ += 2;
}

void AnimationEngine::animSparkle() {
  fadeToBlackBy(leds_, NUM_LEDS, 30);
  for (uint8_t s = 0; s < 3; ++s) {
    if (random8() < 100) {
      leds_[random16(NUM_LEDS)] = randomPartyColor();
    }
  }
}

void AnimationEngine::animComet() {
  fadeToBlackBy(leds_, NUM_LEDS, 40);
  const CRGB c = wheel(hue_);
  const uint8_t head = pos_ % NUM_LEDS;
  leds_[head] = c;
  for (uint8_t t = 1; t <= 3; ++t) {
    const uint8_t idx = (head + NUM_LEDS - t) % NUM_LEDS;
    CRGB tail = c;
    tail.nscale8(255 - t * 64);
    leds_[idx] = tail;
  }
  pos_ = (pos_ + 1) % NUM_LEDS;
  hue_ += 3;
}

void AnimationEngine::animBreathe() {
  const uint8_t breath = beatsin8(15, 0, 255);
  fill_solid(leds_, NUM_LEDS, params_.color);
  FastLED.setBrightness(scale8(breath, params_.brightness));
}

void AnimationEngine::animTwinkle() {
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    if (random8() < 15) {
      leds_[i] = randomPartyColor();
    } else if (random8() < 80) {
      leds_[i].fadeToBlackBy(60);
    }
  }
}

void AnimationEngine::animPolice() {
  FastLED.clear();
  const uint8_t half = NUM_LEDS / 2;
  const bool red = toggle_;
  const uint8_t start = red ? 0 : half;
  const uint8_t end = red ? half : NUM_LEDS;
  for (uint8_t i = start; i < end; ++i) {
    leds_[i] = red ? CRGB::Red : CRGB::Blue;
  }
  toggle_ = !toggle_;
}

void AnimationEngine::animGradient() {
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    leds_[i] = CHSV(hue_ + (i * 256 / NUM_LEDS), 255, 255);
  }
  hue_ += 2;
}

void AnimationEngine::animPartyStrobe() {
  if (toggle_) {
    fill_solid(leds_, NUM_LEDS, randomPartyColor());
  } else {
    FastLED.clear();
  }
  toggle_ = !toggle_;
}

void AnimationEngine::animDisco() {
  FastLED.clear();
  for (uint8_t i = 0; i < NUM_LEDS; i += 4) {
    const CRGB c = randomPartyColor();
    for (uint8_t j = 0; j < 4 && i + j < NUM_LEDS; ++j) {
      if (((pos_ + i) % 8) < 4) {
        leds_[i + j] = c;
      }
    }
  }
  pos_ = (pos_ + 1) % 8;
}

void AnimationEngine::animRave() {
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    if (random8() < 150) {
      leds_[i] = randomPartyColor();
    } else {
      leds_[i].fadeToBlackBy(100);
    }
  }
}

void AnimationEngine::animPartyChase() {
  FastLED.clear();
  const CRGB chaseColors[4] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow};
  const uint8_t spacing = NUM_LEDS / 4;
  for (uint8_t i = 0; i < 4; ++i) {
    const uint8_t ledPos = (pos_ + i * spacing) % NUM_LEDS;
    for (uint8_t j = 0; j < 3; ++j) {
      leds_[(ledPos + j) % NUM_LEDS] = chaseColors[i];
    }
  }
  pos_ = (pos_ + 1) % NUM_LEDS;
}

void AnimationEngine::animRainbowChase() {
  FastLED.clear();
  constexpr uint8_t kChasers = 6;
  constexpr uint8_t kChaseLen = 4;
  const uint8_t spacing = NUM_LEDS / kChasers;
  for (uint8_t c = 0; c < kChasers; ++c) {
    const uint8_t start = (pos_ + c * spacing) % NUM_LEDS;
    const CRGB color = wheel(static_cast<uint8_t>(hue_ + c * 43));
    for (uint8_t i = 0; i < kChaseLen; ++i) {
      CRGB px = color;
      px.nscale8(255 - i * 60);
      leds_[(start + i) % NUM_LEDS] = px;
    }
  }
  pos_ = (pos_ + 1) % NUM_LEDS;
  hue_ += 1;
}

void AnimationEngine::animGradientTwinkle() {
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    CRGB bg = wheel(static_cast<uint8_t>(hue_ + (i * 256 / NUM_LEDS)));
    bg.nscale8(80);
    leds_[i] = bg;
  }
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    if (random8() < 8) {
      leds_[i] = CRGB::White;
    } else if (random8() < 20) {
      leds_[i] = wheel(random8());
    }
  }
  hue_ += 2;
}

// ---------------------------------------------------------------------------
// New v2 effects
// ---------------------------------------------------------------------------
void AnimationEngine::animColorWipe() {
  // Smooth wipe that leaves a dim trail behind the head.
  fadeToBlackBy(leds_, NUM_LEDS, 80);
  leds_[wipeIndex_ % NUM_LEDS] = params_.color;
  wipeIndex_ = (wipeIndex_ + 1) % NUM_LEDS;
  if (wipeIndex_ == 0) {
    // brief pause at the end of the strip
    fill_solid(leds_, NUM_LEDS, params_.color);
  }
}

void AnimationEngine::animOcean() {
  // Layered, slowly drifting sine waves in the blue/cyan/green range.
  const uint8_t t = tick_ * 2;
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    const uint8_t phase1 = static_cast<uint8_t>(t + i * 7);
    const uint8_t phase2 = static_cast<uint8_t>(t * 2 + i * 13);
    const uint8_t a = sin8(phase1);
    const uint8_t b = sin8(phase2);
    const uint8_t v = (a + b) / 2;
    // hue from deep blue (~150) to cyan/green (~90)
    const uint8_t h = 150 - (v * 60 / 255);
    leds_[i] = CHSV(h, 200, 40 + (v * 215 / 255));
  }
}

void AnimationEngine::animPlasma() {
  // Classic plasma: several sine fields summed into an HSV value.
  const uint16_t t = tick_ * 3;
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    const uint8_t v1 = sin8(static_cast<uint8_t>(t + i * 16));
    const uint8_t v2 = sin8(static_cast<uint8_t>(t * 2 + i * 9));
    const uint8_t v3 = sin8(static_cast<uint8_t>(i * 5 + (t >> 1)));
    const uint8_t v = (v1 + v2 + v3) / 3;
    leds_[i] = CHSV(static_cast<uint8_t>(v + hue_), 230, 40 + (v * 215 / 255));
  }
  hue_ += 1;
}

void AnimationEngine::animFireworks() {
  // Decay existing sparks, advance positions, occasionally launch new ones.
  fadeToBlackBy(leds_, NUM_LEDS, 45);

  if (random8() < 28) {
    spawnSpark(random16(NUM_LEDS), randomPartyColor(), 20 + random8(20));
  }

  for (Spark& s : sparks_) {
    if (s.life == 0) continue;
    // Gravity + horizontal drift
    s.x += s.vx / 16;
    s.vx = s.vx * 3 / 4;
    addGlow(s.x, s.color, 220);
    addGlow(s.x - 1, s.color, 80);
    addGlow(s.x + 1, s.color, 80);
    --s.life;
  }
}

// ---------------------------------------------------------------------------
// Cat-ear specific effects
// ---------------------------------------------------------------------------
namespace {
// Distance of a LED from the centre of the strip: 0 = LED nearest the middle
// (LED 18 / 19), EAR_LED_COUNT-1 = outer base of the ear (LED 0 / 37).
inline uint8_t earDistFromCentre(uint8_t led) {
  const uint8_t pos = posInEarHalf(led);
  return earHalfOf(led) == 0
             ? static_cast<uint8_t>(EAR_LED_COUNT - 1 - pos)
             : pos;
}

// Normalised distance from the centre (0..255).
inline uint8_t earDistNorm(uint8_t led) {
  return static_cast<uint8_t>((earDistFromCentre(led) * 255) /
                              (EAR_LED_COUNT - 1));
}
}  // namespace

void AnimationEngine::animEarsAlternate() {
  // Smoothly cross-fade between the left and right ear halves (no harsh
  // per-frame strobe/flash). The strip is split in the middle: LEDs 0..18
  // are the left ear, 19..37 the right ear. Advance phase_ every frame so
  // the transition tracks the speed slider cleanly.
  phase_ += 12;
  const uint8_t leftLvl = sin8(phase_);
  const uint8_t rightLvl = sin8(static_cast<uint8_t>(phase_ + 128));
  const CRGB colA = params_.color;
  const CRGB colB = wheel(static_cast<uint8_t>(hue_ + 128));

  if (phase_ < 6) {
    hue_ += 16;
  }

  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    leds_[i] = blend(colB, colA, earHalfOf(i) == 0 ? leftLvl : rightLvl);
  }
}

void AnimationEngine::animEarsPulse() {
  // Symmetric ripple radiating from the centre of the strip outwards over
  // both ear halves at once. Each half has 19 LEDs; position is measured
  // from the middle of the strip so both ears pulse in mirror image.
  phase_ += 8;
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    const uint8_t wave = sin8(static_cast<uint8_t>(phase_ - earDistNorm(i)));
    leds_[i] = params_.color;
    leds_[i].nscale8(28 + scale8(wave, 227));
  }
}

void AnimationEngine::animEarsRainbow() {
  // Full rainbow across each ear, mirrored around the centre of the strip.
  // Left ear runs hue -> hue+255 from centre to outer tip; the right ear
  // shows the complementary half of the wheel so the two ears contrast.
  hue_ += 3;
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    const uint8_t d = earDistNorm(i);
    const uint8_t h = earHalfOf(i) == 0
                          ? static_cast<uint8_t>(hue_ + d)
                          : static_cast<uint8_t>(hue_ + 128 - d);
    leds_[i] = wheel(h);
  }
}

void AnimationEngine::animEarsGradient() {
  // Mirrored two-colour gradient: params_.color in the middle of the strip
  // blending to a drifting complementary colour at the outer ear tips.
  hue_ += 2;
  const CRGB inner = params_.color;
  const CRGB outer = wheel(static_cast<uint8_t>(hue_ + 96));
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    leds_[i] = blend(inner, outer, earDistNorm(i));
  }
}

void AnimationEngine::animEarsWipe() {
  // Symmetric wipe from the middle outwards. The strip never blanks: LEDs
  // the wipe has not reached yet keep the previous colour, so each new
  // colour paints over the last one instead of cutting to black.
  const uint8_t step = pos_;
  const CRGB next = wheel(hue_);
  const CRGB prev = wheel(static_cast<uint8_t>(hue_ - 43));
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    leds_[i] = earDistFromCentre(i) <= step ? next : prev;
  }
  if (step >= EAR_LED_COUNT - 1) {
    pos_ = 0;
    hue_ += 43;
  } else {
    ++pos_;
  }
}

void AnimationEngine::animEarsChase() {
  // Two mirrored comets running from the centre of the strip to the outer
  // ear tips, cycling through the wheel; the trail fades behind them.
  fadeToBlackBy(leds_, NUM_LEDS, 70);
  const uint8_t d = pos_;
  if (d < EAR_LED_COUNT) {
    const CRGB c = wheel(static_cast<uint8_t>(hue_ + d * 9));
    for (uint8_t i = 0; i < NUM_LEDS; ++i) {
      if (earDistFromCentre(i) == d) leds_[i] = c;
    }
  }
  pos_ = (pos_ + 1) % (EAR_LED_COUNT + 3);
  hue_ += 4;
}

void AnimationEngine::animEarsBreathe() {
  // Both ears breathe as a mirrored gradient between two complementary
  // colours whose hue drifts over time.
  phase_ += 4;
  if (phase_ < 4) hue_ += 2;
  const CRGB a = wheel(hue_);
  const CRGB b = wheel(static_cast<uint8_t>(hue_ + 128));
  const uint8_t breath = 40 + scale8(sin8(phase_), 215);
  for (uint8_t i = 0; i < NUM_LEDS; ++i) {
    CRGB c = blend(a, b, earDistNorm(i));
    c.nscale8(breath);
    leds_[i] = c;
  }
}

void AnimationEngine::animEarsSparkle() {
  // Random multicolour sparkles mirrored on both ear halves.
  fadeToBlackBy(leds_, NUM_LEDS, 40);
  for (uint8_t s = 0; s < 3; ++s) {
    if (random8() < 90) {
      const uint8_t d = random8(EAR_LED_COUNT);
      const CRGB c = randomPartyColor();
      for (uint8_t i = 0; i < NUM_LEDS; ++i) {
        if (earDistFromCentre(i) == d) leds_[i] = c;
      }
    }
  }
}

// ---------------------------------------------------------------------------
// Status
// ---------------------------------------------------------------------------
std::string AnimationEngine::statusString() const {
  char buf[96];
  snprintf(buf, sizeof(buf),
           "MODE:%u,BRIGHTNESS:%u,SPEED:%u,STATE:%s,COLOR:%u,%u,%u", params_.mode,
           params_.brightness, params_.speed, params_.running ? "ON" : "OFF",
           params_.color.r, params_.color.g, params_.color.b);
  return std::string(buf);
}
