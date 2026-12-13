// Social battery simulator: play a scenario through the real battery logic on a desktop.
//
//   make -C firmware/host sim SCENARIO=scenarios/party.txt
//   ./simulate scenarios/party.txt
//
// Scenario lines (blank lines and # comments ignored):
//   <minutes> <quiet|chatter|loud|dBFS> [steps_per_min] [tap]
// e.g. "45 chatter 20" = 45 minutes of conversation, pottering about at 20 steps a minute.
// "tap" taps the badge once at the start of that stretch.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../social_meter/src/meter/SocialBattery.h"

static bool parseSound(const char* word, float* db) {
  if (std::strcmp(word, "quiet") == 0) { *db = -60.0f; return true; }
  if (std::strcmp(word, "chatter") == 0) { *db = -38.0f; return true; }
  if (std::strcmp(word, "loud") == 0) { *db = -20.0f; return true; }
  char* end = nullptr;
  *db = std::strtof(word, &end);
  return end != word && *end == '\0';
}

static std::string leds(uint8_t mask) {
  // Printed as red then green 1-4: R = red lit, G = green lit, . = off
  std::string out;
  out += (mask & 0x01) ? 'R' : '.';
  for (int i = 1; i <= 4; ++i) out += (mask & (1 << i)) ? 'G' : '.';
  return out;
}

static const char* soundName(Sound s) {
  switch (s) {
    case Sound::Loud: return "loud";
    case Sound::Chatter: return "chatter";
    default: return "quiet";
  }
}

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: %s <scenario.txt>\n", argv[0]);
    return 2;
  }
  FILE* f = std::fopen(argv[1], "r");
  if (!f) {
    std::perror(argv[1]);
    return 2;
  }

  MeterSettings s;
  SocialBattery battery(s);
  uint32_t clockMs = 0;
  uint32_t lightUps = 0;
  uint32_t lightsSinceRow = 0;
  bool tapSinceRow = false;
  bool wasOn = false;
  const uint32_t rowEveryMs = 5 * 60000;  // print a row every 5 simulated minutes

  std::printf(" time   charge  level  LEDs   sound    steps/min  display\n");
  std::printf("-----  -------  -----  -----  -------  ---------  -------\n");

  char line[256];
  int lineNo = 0;
  while (std::fgets(line, sizeof line, f)) {
    ++lineNo;
    char* hash = std::strchr(line, '#');
    if (hash) *hash = '\0';
    float minutes = 0, stepRate = 0, db = 0;
    char soundWord[32] = {0}, extra[32] = {0}, extra2[32] = {0};
    int n = std::sscanf(line, "%f %31s %31s %31s", &minutes, soundWord, extra, extra2);
    if (n <= 0) continue;
    if (n < 2 || !parseSound(soundWord, &db)) {
      std::fprintf(stderr, "%s:%d: expected '<minutes> <quiet|chatter|loud|dBFS> [steps] [tap]'\n",
                   argv[1], lineNo);
      return 2;
    }
    bool tap = std::strcmp(extra, "tap") == 0 || std::strcmp(extra2, "tap") == 0;
    if (n >= 3 && std::strcmp(extra, "tap") != 0) stepRate = std::strtof(extra, nullptr);

    uint32_t stretchMs = (uint32_t)(minutes * 60000.0f);
    float stepCarry = 0;
    for (uint32_t t = 0; t < stretchMs; t += s.updateMs) {
      stepCarry += stepRate * s.updateMs / 60000.0f;
      uint32_t steps = (uint32_t)stepCarry;
      stepCarry -= steps;
      battery.update(s.updateMs, steps, db, tap && t == 0);
      clockMs += s.updateMs;

      bool on = battery.displayOn();
      bool justLit = on && !wasOn;
      if (justLit) {
        ++lightUps;
        ++lightsSinceRow;
      }
      if (tap && t == 0) tapSinceRow = true;
      wasOn = on;

      if (clockMs % rowEveryMs == 0) {
        char display[32] = "";
        if (lightsSinceRow > 0) {
          std::snprintf(display, sizeof display, "lit x%u%s", lightsSinceRow,
                        tapSinceRow ? " (tap)" : "");
        }
        std::printf("%2u:%02u  %6.1f%%  %5u  %s  %-7s  %9.0f  %s\n", clockMs / 3600000,
                    (clockMs / 60000) % 60, battery.charge(), battery.level(),
                    leds(battery.levelMask()).c_str(), soundName(battery.sound()),
                    battery.stepsPerMin(), display);
        lightsSinceRow = 0;
        tapSinceRow = false;
      }
    }
  }
  std::fclose(f);
  std::printf("\nEnded at %.1f%% after %u min. LEDs lit %u times.\n", battery.charge(),
              clockMs / 60000, lightUps);
  return 0;
}
