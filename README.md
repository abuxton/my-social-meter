# my-social-meter

A wearable **social battery** meter, worn purely for comedy.

It watches how much you move and how much talking is going on around you, and drains a
little 5-LED gauge on your wrist accordingly. Five green LEDs means you're fully charged
and ready to mingle. One lonely red LED means it's time to go home.

```
Full        ● ● ● ● ●   (all green)
            ● ● ● ●
            ● ● ●
            ● ●
Depleted    ●           (single red)
```

## How it works

- **Movement:** the onboard IMU counts steps and general activity.
- **Talking / noise:** the onboard microphone measures sound level (loudness only; no audio
  is recorded or kept).
- **Battery logic:** activity and noise drain the social battery; quiet time slowly recharges it.
- **Display:** 5 discrete LEDs, 4 green and 1 red, stepping down as the battery drains.

### Deliberately not included

- No data stored, no logging, no history. It forgets everything when switched off.
- No Bluetooth, no phone app, no cloud. We're not doing observability.

## Hardware (current plan)

| Part | Choice | Why |
| --- | --- | --- |
| Board | Seeed XIAO nRF52840 Sense | IMU (with pedometer), PDM mic and LiPo charger all onboard, USB-C, 21 x 17.8 mm |
| Battery | 150 mAh LiPo, ~26 x 21 x 4 mm | Fits behind a watch-sized face |
| LEDs | 4 green + 1 red, 3 mm, 1 kΩ resistors | Low idle draw compared with NeoPixels |
| Switch | Small slide switch | Hard off between wears |
| Charging | USB-C on the XIAO | Charge daily, or every few days in show-on-tap mode |

Rough runtime: about 1 day with the LEDs always on, about 3 days if the LEDs only light
when you tap it. Full parts list and reasoning:
[parts doc](https://claude.ai/artifact/4EepX5JoH6srBY88GS56bg).

The parts choice is still a proposal; the fallback is a XIAO ESP32-C3 with separate IMU
and mic breakouts.

## Roadmap

1. [x] **Parts list:** pick the board, battery, LEDs and switch.
2. [ ] **Firmware:** battery rules plus firmware that runs on simulated input first.
3. [ ] **Breadboard:** wire it up, then tune the step and noise thresholds on real hardware.
4. [ ] **Case:** a 3D printed watch-face case and strap.

## Repo layout

```
firmware/   board code and the social battery rules (step 2)
hardware/   wiring and breadboard notes (step 3)
case/       3D printable case files (step 4)
docs/       design and tuning notes
```

## Licence

Public domain under [the Unlicense](LICENSE). Use it, copy it, wear it, it's for fun.
