// Social battery meter firmware for the Seeed XIAO nRF52840 Sense.
//
// Board core: "Seeed nRF52 Boards" (the non-mbed core; lower sleep current), board
// "Seeed XIAO nRF52840 Sense". Library: "Seeed Arduino LSM6DS3". See firmware/README.md.
//
// This file only talks to hardware. All the rules live in src/meter/SocialBattery.*
// and every adjustable number lives in config.h.
//
// What happens:
//   - The onboard PDM mic is read continuously; each update turns it into one loudness
//     number (dBFS). No audio is kept.
//   - The onboard IMU counts steps in hardware and raises an interrupt when the badge is tapped.
//   - Every MeterSettings::updateMs the readings go into SocialBattery, and the LEDs are
//     set from its answer. The LEDs are dark unless it says the display is on.
//   - Bluetooth is never started. Nothing is written to flash.

#include <Arduino.h>
#include <LSM6DS3.h>
#include <PDM.h>
#include <Wire.h>
#include <math.h>

#include "config.h"
#include "src/meter/SocialBattery.h"

// --- LSM6DS3TR-C registers used here (datasheet names) ---
static const uint8_t REG_CTRL1_XL = 0x10;
static const uint8_t REG_CTRL10_C = 0x19;
static const uint8_t REG_TAP_CFG = 0x58;
static const uint8_t REG_TAP_THS_6D = 0x59;
static const uint8_t REG_INT_DUR2 = 0x5A;
static const uint8_t REG_WAKE_UP_THS = 0x5B;
static const uint8_t REG_MD1_CFG = 0x5E;
static const uint8_t REG_STEP_COUNTER_L = 0x4B;
static const uint8_t REG_STEP_COUNTER_H = 0x4C;

static MeterSettings settings;
static SocialBattery battery(settings);
static LSM6DS3 imu(I2C_MODE, 0x6A);

// Microphone: the PDM callback adds up energy; the main loop turns it into dBFS.
static int16_t micBuffer[256];
static volatile uint64_t micSumSquares = 0;
static volatile uint32_t micSampleCount = 0;

static volatile bool tapFlag = false;
static bool imuOk = false;
static uint16_t lastStepCount = 0;
static uint32_t lastUpdateMs = 0;

static void onMicData() {
  int bytes = PDM.available();
  if (bytes > (int)sizeof(micBuffer)) bytes = sizeof(micBuffer);
  int read = PDM.read(micBuffer, bytes);
  int samples = read / 2;
  uint64_t sum = 0;
  for (int i = 0; i < samples; ++i) {
    int32_t v = micBuffer[i];
    sum += (uint64_t)(v * v);
  }
  micSumSquares += sum;
  micSampleCount += samples;
}

static void onTap() { tapFlag = true; }

// Average loudness since the last call, in dBFS (0 = full scale). Quiet floor of -90.
static float takeSoundDb() {
  noInterrupts();
  uint64_t sum = micSumSquares;
  uint32_t count = micSampleCount;
  micSumSquares = 0;
  micSampleCount = 0;
  interrupts();
  if (count == 0) return -90.0f;
  float rms = sqrtf((float)sum / count);
  if (rms < 1.0f) return -90.0f;
  return 20.0f * log10f(rms / 32768.0f);
}

static uint16_t readStepCount() {
  uint8_t lo = 0, hi = 0;
  imu.readRegister(&lo, REG_STEP_COUNTER_L);
  imu.readRegister(&hi, REG_STEP_COUNTER_H);
  return (uint16_t)((hi << 8) | lo);
}

static bool setupImu() {
  if (imu.begin() != 0) return false;
  uint8_t errors = 0;
  // Accelerometer at 416 Hz, +/-2 g: fast enough for tap detection, pedometer still works.
  errors += imu.writeRegister(REG_CTRL1_XL, 0x60);
  // Embedded functions + pedometer on (same values as Seeed's pedometer example).
  errors += imu.writeRegister(REG_CTRL10_C, 0x3C);
  // Interrupts on, tap on X/Y/Z, pedometer enable bit as in Seeed's example (0x40).
  errors += imu.writeRegister(REG_TAP_CFG, 0x80 | 0x40 | 0x0E);
  // Tap threshold (bits 4:0).
  errors += imu.writeRegister(REG_TAP_THS_6D, TAP_THRESHOLD & 0x1F);
  // Tap timing: DUR=7, QUIET=3, SHOCK=3. Mostly matters for double tap.
  errors += imu.writeRegister(REG_INT_DUR2, 0x7F);
  // Bit 7 chooses single (0) or double (1) tap.
  errors += imu.writeRegister(REG_WAKE_UP_THS, settings.tapNeedsDouble ? 0x80 : 0x00);
  // Route the tap to INT1: single tap = bit 6, double tap = bit 3.
  errors += imu.writeRegister(REG_MD1_CFG, settings.tapNeedsDouble ? 0x08 : 0x40);
  return errors == 0;
}

static void showLeds(uint8_t mask) {
  for (uint8_t i = 0; i < 5; ++i) digitalWrite(LED_PINS[i], (mask & (1 << i)) ? HIGH : LOW);
}

static void bootFlash() {
  // A quick sweep so you can see it's alive after switching on.
  for (uint8_t i = 0; i < 5; ++i) {
    showLeds(1 << i);
    delay(80);
  }
  showLeds(0);
}

void setup() {
#if DEBUG_SERIAL
  Serial.begin(115200);
#endif
  for (uint8_t i = 0; i < 5; ++i) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }
  bootFlash();

  imuOk = setupImu();
  if (imuOk) {
    lastStepCount = readStepCount();
    pinMode(PIN_LSM6DS3TR_C_INT1, INPUT);
    attachInterrupt(digitalPinToInterrupt(PIN_LSM6DS3TR_C_INT1), onTap, RISING);
  }

  PDM.onReceive(onMicData);
  PDM.setGain(MIC_GAIN);
  bool micOk = PDM.begin(1, MIC_SAMPLE_RATE) != 0;

  // If a sensor failed to start, blink red 5 times so it's obvious on the breadboard.
  if (!imuOk || !micOk) {
    for (int i = 0; i < 5; ++i) {
      showLeds(0x01);
      delay(150);
      showLeds(0);
      delay(150);
    }
  }

  battery.reset();
  lastUpdateMs = millis();
}

void loop() {
  uint32_t now = millis();
  uint32_t elapsed = now - lastUpdateMs;
  if (elapsed < settings.updateMs) {
    delay(settings.updateMs - elapsed);  // the core sleeps the CPU during delay()
    return;
  }
  lastUpdateMs = now;

  uint32_t steps = 0;
  if (imuOk) {
    uint16_t count = readStepCount();
    steps = (uint16_t)(count - lastStepCount);  // wraps cleanly at 65535
    lastStepCount = count;
  }

  noInterrupts();
  bool tapped = tapFlag;
  tapFlag = false;
  interrupts();

  float db = takeSoundDb();
  battery.update(elapsed, steps, db, tapped);
  showLeds(battery.ledMask());

#if DEBUG_SERIAL
  static uint32_t lastPrint = 0;
  if (tapped || now - lastPrint >= 1000) {
    lastPrint = now;
    Serial.print("dB=");
    Serial.print(db, 1);
    Serial.print(" steps/min=");
    Serial.print(battery.stepsPerMin(), 0);
    Serial.print(" charge=");
    Serial.print(battery.charge(), 1);
    Serial.print(" level=");
    Serial.print(battery.level());
    Serial.println(tapped ? " TAP" : "");
  }
#endif
}
