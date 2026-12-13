# Social battery rules

How the meter decides how much social energy you have left, and when it shows you.
Every number below is a default. They all live in one place,
[`firmware/social_meter/config.h`](../firmware/social_meter/config.h), and are expected
to change once real sensors are reading real conversations (step 3 of the roadmap).

## The charge

- The battery is a number from 0 to 100.
- **Switching on starts you at 100.** Nothing is stored, so every wear is a fresh start.
  (Having a lie down with the switch off is, scientifically, a full recharge.)
- The meter updates 10 times a second, but all rates are given per minute so they are
  easy to reason about.

## What the microphone hears

The mic only measures loudness. No audio is recorded, kept or sent anywhere. Each tenth of
a second the loudness is sorted into one of three bands:

| Band | Default threshold | Meaning |
| --- | --- | --- |
| Quiet | below -45 dBFS | Alone, reading, a calm office |
| Chatter | -45 to -30 dBFS | Conversation nearby or with you |
| Loud | above -30 dBFS | Party, pub, open-plan stand-up gone wrong |

The dBFS thresholds are placeholders until we measure the real mic in step 3.

## What drains and what recharges

| Situation | Rate per minute | From full to empty / empty to full |
| --- | --- | --- |
| Chatter | -0.6 | about 2 h 45 min of solid conversation |
| Loud | -1.2 | about 1 h 25 min of party |
| Moving while it's noisy ("working the room") | extra -0.3 | |
| Quiet, after 2 min of peace | +0.4 | about 4 h 10 min of quiet |
| Moving while it's quiet ("a nice walk") | extra +0.4 | about 2 h of quiet walking |

"Moving" means the step counter has averaged at least 60 steps a minute over roughly the
last minute. The meter is worn as a badge on your chest, which suits the IMU's built-in
step counter better than a wrist would (no false steps from waving your hands about).
Clipped to clothing it may miss some steps or wobble; the threshold gets tuned in step 3.

Short pauses do not count as quiet. Recharging only starts after 2 minutes without any
chatter or loud noise, so a lull in conversation doesn't top you back up.

### Steps: drain or recharge? (open question)

The default treats steps differently depending on the noise around you:

- Walking around somewhere noisy is mingling, so it drains a little faster.
- Walking somewhere quiet is a walk to clear your head, so it recharges a little faster.

The reasoning: steps on their own say little about how social you've been, but steps plus
noise is a decent sign you're doing the rounds at a party. **adam to decide.** If you'd
rather steps always drain (or never count), it's a settings change, not a rewrite: set
`walkRechargePerMin` to `0` or make it negative.

## The display

Five LEDs on the front of the badge: four green and one red. They are dark by default to
save battery.

| Charge | LEDs |
| --- | --- |
| 81-100 | 4 green |
| 61-80 | 3 green |
| 41-60 | 2 green |
| 21-40 | 1 green |
| 6-20 | red only |
| 0-5 | red, blinking (go home) |

The pattern for each level is a small table in `config.h`, so it can be changed to a
bar graph that always includes the red LED.

### When the LEDs light

| Trigger | Default | Setting |
| --- | --- | --- |
| Tap the badge | show for 5 s | `displayOnMs`, `tapNeedsDouble` |
| Continuous loud noise | after 10 s of loud | `loudTriggerSeconds` |
| Gaps allowed inside "continuous" | up to 2 s | `loudGapToleranceMs` |
| Cooldown before loud noise can trigger again | 60 s | `loudCooldownSeconds` |

The cooldown stops it flashing nonstop in a loud bar. A tap always works, even during
the cooldown. After a loud trigger the 10 s count starts again from zero.

## Deliberately not included

- No history, no logging, no storage. Turning it off forgets everything.
- No Bluetooth, no app. The only output is the five LEDs.
- An optional `DEBUG_SERIAL` switch prints live readings over USB while tuning on a
  breadboard. It is off by default and still stores nothing.
