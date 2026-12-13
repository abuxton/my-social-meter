# Firmware

Firmware for the social battery meter on a **Seeed XIAO nRF52840 Sense**. The rules it
follows are written up in [docs/battery-rules.md](../docs/battery-rules.md).

```
firmware/
  social_meter/              the Arduino sketch (open this folder in the Arduino IDE)
    social_meter.ino         hardware only: mic, IMU, LEDs
    config.h                 every adjustable number, in one place
    src/meter/SocialBattery  the battery rules, no hardware code at all
  host/                      runs the same rules on your computer
    test_social_battery.cpp  tests for the rules
    simulate.cpp             plays a made-up evening through the meter
    scenarios/               party, office day, quiet Sunday
```

## Try it without hardware

Needs a C++ compiler and `make` (macOS: `xcode-select --install`; Linux: `build-essential`).

```sh
make -C firmware/host test
make -C firmware/host sim SCENARIO=scenarios/party.txt
```

The simulator prints the charge, the LED pattern and how often the LEDs lit, every five
simulated minutes. Write your own scenario: one line per stretch of time,
`<minutes> <quiet|chatter|loud|dBFS> [steps_per_min] [tap]`, for example
`45 chatter 20 tap`.

To try different rules, edit `social_meter/config.h` and run the simulator again.

## Put it on the board

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. In **Preferences > Additional boards manager URLs** add
   `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`.
3. In **Boards Manager** install **Seeed nRF52 Boards** (not the "mbed-enabled" one; this
   one sleeps at lower current). Select **Seeed XIAO nRF52840 Sense**.
4. In **Library Manager** install **Seeed Arduino LSM6DS3**.
5. Open `firmware/social_meter/social_meter.ino`, plug in the XIAO over USB-C, and upload.

On switch-on the LEDs sweep once. If the red LED then blinks five times, the mic or the
IMU didn't start.

For tuning on the breadboard (step 3), set `DEBUG_SERIAL` to `1` in `config.h` and open the
Serial Monitor at 115200 baud to see live loudness, step rate and charge. Nothing is stored.

## Not tested on hardware yet

The rules are covered by the desktop tests, and CI compiles the sketch for the board. The
sensor settings (mic gain, dBFS thresholds, tap threshold) are starting guesses until the
parts arrive.
