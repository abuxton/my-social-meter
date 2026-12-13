// Desktop tests for the social battery rules. Run with: make -C firmware/host test
#include <cmath>
#include <cstdio>

#include "../social_meter/src/meter/SocialBattery.h"

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                    \
  do {                                                                 \
    ++checks;                                                          \
    if (!(cond)) {                                                     \
      ++failures;                                                      \
      std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);    \
    }                                                                  \
  } while (0)

#define CHECK_NEAR(a, b, tol) CHECK(std::fabs((a) - (b)) <= (tol))

static const float QUIET = -60.0f;
static const float CHATTER = -40.0f;
static const float LOUD = -20.0f;

// Run the meter for `ms` at a steady sound level and step rate, in updateMs ticks.
static void run(SocialBattery& b, const MeterSettings& s, uint32_t ms, float db,
                float stepsPerMin = 0.0f) {
  float stepCarry = 0.0f;
  for (uint32_t t = 0; t < ms; t += s.updateMs) {
    stepCarry += stepsPerMin * s.updateMs / 60000.0f;
    uint32_t steps = (uint32_t)stepCarry;
    stepCarry -= steps;
    b.update(s.updateMs, steps, db, false);
  }
}

static void test_starts_full_and_dark() {
  MeterSettings s;
  SocialBattery b(s);
  CHECK_NEAR(b.charge(), 100.0f, 0.001f);
  CHECK(b.level() == 5);
  CHECK(!b.displayOn());
  CHECK(b.ledMask() == 0);
  CHECK(b.levelMask() == 0x1F);  // all five lit
}

static void test_classify() {
  MeterSettings s;
  SocialBattery b(s);
  CHECK(b.classify(-60) == Sound::Quiet);
  CHECK(b.classify(-45) == Sound::Chatter);
  CHECK(b.classify(-35) == Sound::Chatter);
  CHECK(b.classify(-30) == Sound::Loud);
}

static void test_chatter_drains_at_rate() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 10 * 60000, CHATTER);
  CHECK_NEAR(b.charge(), 100.0f - 6.0f, 0.05f);  // 0.6 per min for 10 min
}

static void test_loud_drains_faster() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 10 * 60000, LOUD);
  CHECK_NEAR(b.charge(), 100.0f - 12.0f, 0.05f);
}

static void test_moving_while_noisy_drains_extra() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 2 * 60000, CHATTER, 100);  // warm up the step average
  float before = b.charge();
  CHECK(b.isMoving());
  run(b, s, 10 * 60000, CHATTER, 100);
  CHECK_NEAR(before - b.charge(), 9.0f, 0.1f);  // (0.6 + 0.3) * 10
}

static void test_quiet_recharges_after_delay() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 50 * 60000, CHATTER);  // down to ~70
  float drained = b.charge();
  run(b, s, s.rechargeDelayMs - s.updateMs, QUIET);
  CHECK_NEAR(b.charge(), drained, 0.001f);  // no recharge during the delay
  run(b, s, 10 * 60000 + s.updateMs, QUIET);
  CHECK_NEAR(b.charge(), drained + 4.0f, 0.05f);
}

static void test_short_lull_does_not_recharge() {
  MeterSettings s;
  SocialBattery b(s);
  for (int i = 0; i < 20; ++i) {
    run(b, s, 60000, CHATTER);
    run(b, s, 60000, QUIET);  // 1 min lulls, shorter than the 2 min delay
  }
  CHECK_NEAR(b.charge(), 100.0f - 12.0f, 0.1f);
}

static void test_quiet_walk_drains() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 50 * 60000, CHATTER);
  run(b, s, 3 * 60000, QUIET, 100);  // delay passes, step average warms up
  float before = b.charge();
  CHECK(b.isMoving());
  run(b, s, 10 * 60000, QUIET, 100);
  CHECK_NEAR(before - b.charge(), 3.0f, 0.1f);  // 0.3 * 10, and no recharge
}

static void test_charge_clamps() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 10 * 60000, QUIET);
  CHECK_NEAR(b.charge(), 100.0f, 0.001f);
  run(b, s, 200 * 60000, LOUD);
  CHECK_NEAR(b.charge(), 0.0f, 0.001f);
  CHECK(b.level() == 1);
}

static void test_levels_and_patterns() {
  MeterSettings s;
  SocialBattery b(s);
  // Chatter drains 0.6/min, so N minutes of chatter = 100 - 0.6N.
  run(b, s, 30 * 60000, CHATTER);  // 82
  CHECK(b.level() == 5);
  run(b, s, 10 * 60000, CHATTER);  // 76
  CHECK(b.level() == 4);
  CHECK(b.levelMask() == 0x0F);
  run(b, s, 30 * 60000, CHATTER);  // 58
  CHECK(b.level() == 3);
  CHECK(b.levelMask() == 0x07);
  run(b, s, 35 * 60000, CHATTER);  // 37
  CHECK(b.level() == 2);
  CHECK(b.levelMask() == 0x03);
  run(b, s, 25 * 60000, CHATTER);  // 22
  CHECK(b.level() == 2);
  run(b, s, 10 * 60000, CHATTER);  // 16
  CHECK(b.level() == 1);
  CHECK(b.levelMask() == 0x01);  // red only
}

static void test_tap_shows_then_hides() {
  MeterSettings s;
  SocialBattery b(s);
  b.update(s.updateMs, 0, QUIET, true);
  CHECK(b.displayOn());
  CHECK(b.ledMask() == 0x1F);
  run(b, s, s.displayOnMs - 2 * s.updateMs, QUIET);
  CHECK(b.displayOn());
  run(b, s, 2 * s.updateMs, QUIET);
  CHECK(!b.displayOn());
  CHECK(b.ledMask() == 0);
}

static void test_loud_for_ten_seconds_shows() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 9900, LOUD);
  CHECK(!b.displayOn());
  run(b, s, 100, LOUD);
  CHECK(b.displayOn());
}

static void test_loud_trigger_is_adjustable() {
  MeterSettings s;
  s.loudTriggerSeconds = 3;
  SocialBattery b(s);
  run(b, s, 2900, LOUD);
  CHECK(!b.displayOn());
  run(b, s, 100, LOUD);
  CHECK(b.displayOn());
}

static void test_chatter_does_not_trigger_display() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 60000, CHATTER);
  CHECK(!b.displayOn());
}

static void test_short_gaps_keep_loud_run_going() {
  MeterSettings s;
  SocialBattery b(s);
  for (int i = 0; i < 4; ++i) {
    run(b, s, 2000, LOUD);
    run(b, s, 1000, CHATTER);  // 1 s pause, under the 2 s tolerance
  }
  // 4 x (2 s loud + 1 s pause) = 12 s of "continuous" loud
  CHECK(b.displayOn());
}

static void test_long_gap_resets_loud_run() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 8000, LOUD);
  run(b, s, 3000, QUIET);  // longer than the 2 s tolerance
  run(b, s, 8000, LOUD);
  CHECK(!b.displayOn());
  run(b, s, 2000, LOUD);
  CHECK(b.displayOn());
}

static void test_cooldown_blocks_repeat_loud_trigger() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 10000, LOUD);
  CHECK(b.displayOn());
  run(b, s, 280000, LOUD);  // still loud, but inside the 5 min cooldown
  CHECK(!b.displayOn());
  run(b, s, 20000, LOUD);  // 5 min after the first trigger, and still loud
  CHECK(b.displayOn());
}

static void test_tap_works_during_cooldown() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 10000, LOUD);
  run(b, s, 6000, QUIET);
  CHECK(!b.displayOn());
  b.update(s.updateMs, 0, QUIET, true);
  CHECK(b.displayOn());
}

static void test_red_blinks_when_critical() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 200 * 60000, LOUD);
  b.update(s.updateMs, 0, LOUD, true);
  bool sawOn = false, sawOff = false;
  for (int i = 0; i < 10; ++i) {
    b.update(s.updateMs, 0, LOUD, false);
    if (b.ledMask() & 0x01) sawOn = true; else sawOff = true;
  }
  CHECK(sawOn && sawOff);
}

static void test_reset_restores_full() {
  MeterSettings s;
  SocialBattery b(s);
  run(b, s, 60 * 60000, LOUD);
  b.update(s.updateMs, 0, LOUD, true);
  b.reset();
  CHECK_NEAR(b.charge(), 100.0f, 0.001f);
  CHECK(!b.displayOn());
}

int main() {
  struct { const char* name; void (*fn)(); } tests[] = {
      {"starts full and dark", test_starts_full_and_dark},
      {"classify sound", test_classify},
      {"chatter drains at rate", test_chatter_drains_at_rate},
      {"loud drains faster", test_loud_drains_faster},
      {"moving while noisy drains extra", test_moving_while_noisy_drains_extra},
      {"quiet recharges after delay", test_quiet_recharges_after_delay},
      {"short lull does not recharge", test_short_lull_does_not_recharge},
      {"quiet walk drains", test_quiet_walk_drains},
      {"charge clamps 0..100", test_charge_clamps},
      {"levels and LED patterns", test_levels_and_patterns},
      {"tap shows then hides", test_tap_shows_then_hides},
      {"10 s of loud shows", test_loud_for_ten_seconds_shows},
      {"loud trigger is adjustable", test_loud_trigger_is_adjustable},
      {"chatter does not trigger", test_chatter_does_not_trigger_display},
      {"short gaps keep loud run", test_short_gaps_keep_loud_run_going},
      {"long gap resets loud run", test_long_gap_resets_loud_run},
      {"cooldown blocks repeat", test_cooldown_blocks_repeat_loud_trigger},
      {"tap works during cooldown", test_tap_works_during_cooldown},
      {"red blinks when critical", test_red_blinks_when_critical},
      {"reset restores full", test_reset_restores_full},
  };
  for (auto& t : tests) {
    int before = failures;
    t.fn();
    std::printf("%s %s\n", failures == before ? "ok  " : "FAIL", t.name);
  }
  std::printf("\n%d checks, %d failed\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
