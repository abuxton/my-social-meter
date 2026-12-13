// The social battery rules, with no hardware in sight.
// The board firmware and the desktop simulator/tests both drive this class the same way:
// call update() with what the sensors saw since the last call, then read the LEDs back.
#pragma once

#include <stdint.h>

#include "../../config.h"

enum class Sound : uint8_t { Quiet, Chatter, Loud };

class SocialBattery {
 public:
  explicit SocialBattery(const MeterSettings& settings);

  // Back to a full battery with the LEDs dark (what switching on does).
  void reset();

  // Feed one update.
  //   elapsedMs - time since the previous update
  //   steps     - steps counted since the previous update
  //   soundDb   - average loudness over that time, in dBFS
  //   tapped    - a tap was detected since the previous update
  void update(uint32_t elapsedMs, uint32_t steps, float soundDb, bool tapped);

  float charge() const { return charge_; }  // 0..100
  uint8_t level() const;                    // 1..5
  Sound sound() const { return sound_; }
  float stepsPerMin() const { return stepsPerMin_; }
  bool isMoving() const;
  bool displayOn() const { return displayLeftMs_ > 0; }

  // Which LEDs should be lit right now: bit 0 = red, bits 1-4 = green 1-4.
  // Returns 0 while the display is off.
  uint8_t ledMask() const;

  // The pattern the LEDs would show if they were on (useful for the simulator).
  uint8_t levelMask() const;

  Sound classify(float soundDb) const;

 private:
  void updateCharge(uint32_t elapsedMs);
  void updateDisplay(uint32_t elapsedMs, bool tapped);
  void showFor(uint32_t ms);

  const MeterSettings& s_;
  float charge_;
  Sound sound_;
  float stepsPerMin_;
  uint32_t quietMs_;        // how long it has been quiet
  uint32_t loudRunMs_;      // length of the current run of loud noise
  uint32_t loudGapMs_;      // length of the current gap inside a loud run
  uint32_t cooldownLeftMs_; // time before loud noise may trigger the display again
  uint32_t displayLeftMs_;  // time the LEDs stay lit
  uint32_t clockMs_;        // running time, only used to blink the red LED
};
