# Louis RC Train: Version 1 complete (22 December 2026)

A remote-controlled toy train. An XIAO RP2040 reads an IR remote and drives the train
motor through a DRV8833. Whistle on a buzzer. Everything below works and was tested on
the real hardware.

Older background (wiring, button codes, controls): `Arduino/Louis_RCTrain_Project_Summary.md`.
That summary lists LEFT as 0x0B; this remote sends 0x08 (the header file is correct).
The `Arduino/` folder holds the original Arduino IDE sketches (the PlatformIO port replaced them).

## If you pick this up again

1. Open the folder in VS Code with the PlatformIO extension. The code is `src/main.cpp`
   and `include/Louis_RCTrain.h`; `platformio.ini` has the board and libraries
   (IRremote, Adafruit NeoPixel). Libraries download on first build.
2. Build/upload with the PlatformIO status bar icons, or `pio run -t upload`.
   (`pio` may not be on the PATH; it lives at `%USERPROFILE%\.platformio\penv\Scripts\pio.exe`.)
3. If the upload says no device was found: unplug USB, hold the **B** button, plug in USB,
   release. A drive called RPI-RP2 appears. Then upload. Close the Serial Monitor before
   uploading (it holds the port, normally COM4).
4. Unplug the battery or buck-boost from the XIAO's 5 V pin before using USB for a long
   session, so the two supplies don't fight.
5. The code in `src/main.cpp` may be newer than what is on the board (the whistle
   constants were still being tuned at the end). Upload once to be sure.

## Hardware

| Part | Connection |
|---|---|
| XIAO RP2040 | Powered from the buck-boost (5 V pin) or USB |
| IR receiver | OUT to D2, GND, VCC to **3V3** |
| DRV8833, motor channel | IN1 from D6, IN2 from D7, motor on OUT1/OUT2 |
| DRV8833, buzzer channel | IN3 from D4, IN4 from D5, buzzer on OUT3/OUT4 |
| Buzzer | CMT-1285C-035 magnetic buzzer, across OUT3/OUT4 (polarity doesn't matter) |
| Power | 2S Li battery into a buck-boost set to about 5.1 V; feeds the XIAO and the DRV8833 |
| Ground | All grounds joined (battery, buck-boost, DRV8833, XIAO, IR receiver) |
| Spare | D3 is free. A 100 to 470 uF capacitor across the DRV8833 supply is recommended |

The on-board RGB LED shows state: red stopped, green forward, blue reverse.

## Controls (this remote)

| Button | Code | Action |
|---|---|---|
| UP | 0x18 | Faster (40 first, then +10 up to 200) |
| DOWN | 0x52 | Slower (down to 0) |
| RIGHT | 0x5A | Forward |
| LEFT | 0x08 | Reverse |
| OK | 0x1C | Stop |
| STAR | 0x16 | Whistle (double toot) |

- Held buttons are ignored: repeat frames are filtered, one step per press.
- Reversing while moving stops the motor for `REVERSE_PAUSE_MS` (500 ms) first. It is
  non-blocking, so the whistle and remote keep working.

## Whistle

Software: double toot, non-blocking, in `updateWhistle()` called from `loop()`.
- The drive is a **sine wave**, 16 steps per cycle (`WHISTLE_STEPS`), made with hardware
  PWM. The sign of the sine picks IN3 or IN4, its size sets the PWM duty. The sine table
  is precomputed in `setup()` because `sin()` is too slow in the loop.
- Volume ramps (ramp in, fade out) scale the PWM duty, so the tone doesn't change with
  volume. An earlier version ramped volume with pulse width, which changed the timbre
  ("ray-doh-ray"). A square wave also sounded fuzzy at full volume; the sine is clean.
- `tone()` gave only a hiss on this buzzer, so it isn't used.
- Driven across the DRV8833's second H-bridge so the buzzer sees +/-5 V: about 6 dB louder
  than the earlier single transistor on D3 (no longer used).
- `analogWriteFreq(25000)` is global on the RP2040, so the **motor's PWM also runs at
  25 kHz** (default is 1 kHz). Motor works; watch low-speed behaviour if it ever stalls.
- Sweep test: the buzzer is loudest around 2 kHz; lower pitches are deeper but quieter.

Settings (constants at the top of `src/main.cpp`), values as of the end of this session:

| Constant | Value | Meaning |
|---|---|---|
| `WHISTLE_HZ` | 1700 | Pitch |
| `WHISTLE_MS` | 700 | Length of first toot |
| `WHISTLE2_MS` | 1400 | Length of second toot |
| `WHISTLE_GAP_MS` | 250 | Silence between toots |
| `WHISTLE_RAMP_MS` | 500 | Volume swell at the start of each toot |
| `WHISTLE_FALL_MS` | 100 | Volume fade at the end of each toot |
| `WHISTLE_MIN_VOLUME` | 0.01 | Quietest point of the ramps (1.0 = full) |
| `WHISTLE_MAX_VOLUME` | 0.8 | Loudest volume (1.0 = full) |
| `WHISTLE_STEPS` | 16 | Steps per sine cycle |
| `WHISTLE_PWM_HZ` | 25000 | PWM rate for volume (also the motor's, global) |
| `WHISTLE_WOBBLE_HZ` | 8 | Vibrato depth, +/- Hz (0 = steady) |
| `WHISTLE_WOBBLE_RATE` | 0.05 | Vibrato speed, radians per ms |

## Known loose ends

- A temporary `Cmd: 0x..` serial print is still in `loop()` (harmless; for button testing).
- Speed steps are +10 per press, so reaching full speed takes about 16 presses. A slow
  auto-repeat for a held UP/DOWN would help.
- Not under version control; the folder lives in OneDrive. `git init` if you want history.

## Old XIAO board: set aside

It would not store any program: flash read back blank, and a verified write of a
minimal blink failed. Not tried as a bare board with all wires removed, so wiring
is not fully ruled out. Label it so it isn't mixed up with the new one.
