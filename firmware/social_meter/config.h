// Every adjustable number for the social battery meter lives in this file.
// The rules behind these numbers are explained in docs/battery-rules.md.
#pragma once

#include <stdint.h>

// ---------------------------------------------------------------------------
// Behaviour settings (used by the hardware-free battery logic and the simulator)
// ---------------------------------------------------------------------------
struct MeterSettings {
  // How often the firmware feeds a new reading into the battery logic.
  uint32_t updateMs = 100;

  // --- Sound bands, in dBFS (0 = loudest the mic can report). Tune in step 3. ---
  float chatterDb = -45.0f;  // at or above this is chatter
  float loudDb = -30.0f;     // at or above this is loud

  // --- Drain and recharge, in charge points per minute (charge is 0..100). ---
  float chatterDrainPerMin = 0.6f;   // ~2h45m of conversation from full to empty
  float loudDrainPerMin = 1.2f;      // ~1h25m of party from full to empty
  float minglingDrainPerMin = 0.3f;  // extra drain when moving AND it's noisy
  float quietRechargePerMin = 0.4f;  // ~4h10m of quiet from empty to full
  float walkRechargePerMin = 0.4f;   // extra recharge when moving AND it's quiet
                                     // (set to 0, or negative, if steps shouldn't help)
  uint32_t rechargeDelayMs = 120000; // quiet needed before recharging starts (2 min)

  // --- Movement ---
  float movingStepsPerMin = 60.0f;   // average step rate that counts as "moving"
  uint32_t stepAverageMs = 60000;    // how long the step-rate average looks back (roughly)

  // --- Display: when the LEDs light ---
  uint32_t displayOnMs = 5000;          // how long the LEDs stay lit once triggered
  uint32_t loudTriggerSeconds = 10;     // continuous loud noise needed to light up
  uint32_t loudGapToleranceMs = 2000;   // gaps shorter than this don't break "continuous"
  uint32_t loudCooldownSeconds = 60;    // after a loud trigger, wait this long before another
  bool tapNeedsDouble = false;          // true = double tap only (fewer accidental bumps)

  // --- Display: what the LEDs show ---
  // Charge above each threshold gives that level: >80 = 5, >60 = 4, >40 = 3, >20 = 2, else 1.
  float levelThresholds[4] = {80.0f, 60.0f, 40.0f, 20.0f};
  // At or below this charge the red LED blinks.
  float criticalCharge = 5.0f;
  uint32_t blinkPeriodMs = 500;
  // LED pattern for levels 1..5. Bit 0 = red, bits 1-4 = green 1-4 (green 1 next to red).
  // Default: full = all four green, stepping down to the single red.
  // For a bar graph that always includes red, use {0x01, 0x03, 0x07, 0x0F, 0x1F}.
  uint8_t levelPattern[5] = {0x01, 0x02, 0x06, 0x0E, 0x1E};
};

// ---------------------------------------------------------------------------
// Hardware settings (only used by the board firmware)
// ---------------------------------------------------------------------------

// LED pins on the XIAO, in pattern bit order: red, green 1, green 2, green 3, green 4.
// Wiring is covered in step 3; change these to match however you solder it.
static const uint8_t LED_PINS[5] = {0, 1, 2, 3, 4};  // D0..D4

// Microphone (PDM). Gain 0..80; Adafruit's default is 20. Raise if speech reads too quiet.
static const int MIC_SAMPLE_RATE = 16000;
static const int MIC_GAIN = 20;

// Tap sensitivity on the IMU, 0..31 (higher = harder tap needed). Tune in step 3.
static const uint8_t TAP_THRESHOLD = 12;

// Set to 1 to print live readings over USB serial while tuning. Nothing is stored either way.
#define DEBUG_SERIAL 0
