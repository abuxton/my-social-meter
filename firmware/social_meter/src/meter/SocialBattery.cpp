#include "SocialBattery.h"

namespace {

const float kMsPerMin = 60000.0f;

float clampCharge(float v) {
  if (v < 0.0f) return 0.0f;
  if (v > 100.0f) return 100.0f;
  return v;
}

uint32_t countDown(uint32_t left, uint32_t elapsed) {
  return left > elapsed ? left - elapsed : 0;
}

}  // namespace

SocialBattery::SocialBattery(const MeterSettings& settings) : s_(settings) { reset(); }

void SocialBattery::reset() {
  charge_ = 100.0f;
  sound_ = Sound::Quiet;
  stepsPerMin_ = 0.0f;
  quietMs_ = 0;
  loudRunMs_ = 0;
  loudGapMs_ = 0;
  cooldownLeftMs_ = 0;
  displayLeftMs_ = 0;
  clockMs_ = 0;
}

Sound SocialBattery::classify(float soundDb) const {
  if (soundDb >= s_.loudDb) return Sound::Loud;
  if (soundDb >= s_.chatterDb) return Sound::Chatter;
  return Sound::Quiet;
}

bool SocialBattery::isMoving() const { return stepsPerMin_ >= s_.movingStepsPerMin; }

void SocialBattery::update(uint32_t elapsedMs, uint32_t steps, float soundDb, bool tapped) {
  if (elapsedMs == 0) {
    if (tapped) showFor(s_.displayOnMs);
    return;
  }
  clockMs_ += elapsedMs;
  sound_ = classify(soundDb);

  // Step rate: an exponential moving average that forgets over about stepAverageMs.
  float instantRate = steps * kMsPerMin / elapsedMs;
  float weight = s_.stepAverageMs > 0 ? (float)elapsedMs / s_.stepAverageMs : 1.0f;
  if (weight > 1.0f) weight = 1.0f;
  stepsPerMin_ += (instantRate - stepsPerMin_) * weight;

  if (sound_ == Sound::Quiet) {
    quietMs_ += elapsedMs;
  } else {
    quietMs_ = 0;
  }

  updateCharge(elapsedMs);
  updateDisplay(elapsedMs, tapped);
}

void SocialBattery::updateCharge(uint32_t elapsedMs) {
  float perMin = 0.0f;
  switch (sound_) {
    case Sound::Loud:
      perMin = -s_.loudDrainPerMin;
      if (isMoving()) perMin -= s_.minglingDrainPerMin;
      break;
    case Sound::Chatter:
      perMin = -s_.chatterDrainPerMin;
      if (isMoving()) perMin -= s_.minglingDrainPerMin;
      break;
    case Sound::Quiet:
      if (quietMs_ >= s_.rechargeDelayMs) {
        perMin = s_.quietRechargePerMin;
        if (isMoving()) perMin += s_.walkRechargePerMin;
      }
      break;
  }
  charge_ = clampCharge(charge_ + perMin * elapsedMs / kMsPerMin);
}

void SocialBattery::updateDisplay(uint32_t elapsedMs, bool tapped) {
  displayLeftMs_ = countDown(displayLeftMs_, elapsedMs);
  cooldownLeftMs_ = countDown(cooldownLeftMs_, elapsedMs);

  // Continuous loud noise, allowing short gaps (people pause for breath).
  if (sound_ == Sound::Loud) {
    loudRunMs_ += loudGapMs_ + elapsedMs;  // a short gap counts as part of the run
    loudGapMs_ = 0;
  } else if (loudRunMs_ > 0) {
    loudGapMs_ += elapsedMs;
    if (loudGapMs_ >= s_.loudGapToleranceMs) {
      loudRunMs_ = 0;
      loudGapMs_ = 0;
    }
  }

  if (loudRunMs_ >= s_.loudTriggerSeconds * 1000UL && cooldownLeftMs_ == 0) {
    showFor(s_.displayOnMs);
    cooldownLeftMs_ = s_.loudCooldownSeconds * 1000UL;
    loudRunMs_ = 0;
    loudGapMs_ = 0;
  }

  if (tapped) showFor(s_.displayOnMs);  // a tap ignores the cooldown
}

void SocialBattery::showFor(uint32_t ms) {
  if (ms > displayLeftMs_) displayLeftMs_ = ms;
}

uint8_t SocialBattery::level() const {
  for (uint8_t i = 0; i < 4; ++i) {
    if (charge_ > s_.levelThresholds[i]) return 5 - i;
  }
  return 1;
}

uint8_t SocialBattery::levelMask() const { return s_.levelPattern[level() - 1] & 0x1F; }

uint8_t SocialBattery::ledMask() const {
  if (!displayOn()) return 0;
  uint8_t mask = levelMask();
  if (charge_ <= s_.criticalCharge && s_.blinkPeriodMs > 0) {
    bool blinkOn = (clockMs_ / (s_.blinkPeriodMs / 2 > 0 ? s_.blinkPeriodMs / 2 : 1)) % 2 == 0;
    if (!blinkOn) mask &= ~0x01;
  }
  return mask;
}
