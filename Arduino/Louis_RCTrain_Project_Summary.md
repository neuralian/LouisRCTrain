# Louis Remote-Controlled Train Project --- Chat Summary

**Last updated:** 21 December 2026\
**Purpose:** Build and program an infrared (IR) remote-controlled model
train using an Arduino-compatible Seeed XIAO RP2040.

## 1. Hardware

  -----------------------------------------------------------------------
  Component                           Details / current setup
  ----------------------------------- -----------------------------------
  Microcontroller                     Seeed XIAO RP2040, marked
                                      `Model: XIAO-RP2040`; described as
                                      an early board revision

  IR receiver                         TSOP1838, 3-pin

  Motor driver                        DRV8833 breakout board

  Motor                               5 V DC motor

  Logic/programming power             XIAO powered from computer via
                                      USB-C

  Motor power                         Separate 5 V supply

  IDE                                 Arduino IDE 2.3.10

  Computer                            Windows (paths shown in build
                                      output)
  -----------------------------------------------------------------------

### Wiring used / tested

-   TSOP1838 output is connected to XIAO **D2**.
-   The receiver was intended to use XIAO **3.3 V** and **GND**. Check
    the receiver's actual pin order against its datasheet before
    reconnecting or changing wiring.
-   DRV8833 **IN1 → XIAO D6**.
-   DRV8833 **IN2 → XIAO D7**.
-   Motor connected across **OUT1** and **OUT2**.
-   The motor supply connects to the driver's motor-supply input and
    GND. The XIAO, driver and motor-supply negative must share a common
    GND.
-   XIAO remains connected to the computer by USB-C for programming and
    Serial Monitor.
-   The separate 5 V supply powers the motor driver/motor; USB-C alone
    does not provide the motor supply.

**Hardware test result:** The motor test sketch was run successfully.
The motor ran in one direction, stopped, ran in the opposite direction,
and stopped as expected.

### DRV8833 breakout notes

A photo of the actual breakout showed a jumper/pads marked **J1 / EEP**,
with nearby `en` and `sleep` markings. The user reported that the EEP
pads were **not bridged**. Despite that, the motor test worked. Do not
assume the jumper needs soldering; the working motor test demonstrates
that the present arrangement can drive the motor.

## 2. Arduino board package and IR library

-   The Seeed SAMD board package was initially installed, but it is for
    other Seeed boards and did not list the XIAO RP2040.

-   The Earle Philhower RP2040 core was then installed using this Boards
    Manager URL:

    `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`

-   The Seeed package URL previously used was:

    `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`

-   Arduino IDE's Additional Boards Manager URLs field accepted
    comma-separated URLs; the small editor beside the field may also
    allow one URL per line.

-   Both board packages are installed. The exact selected board/core was
    not established in the conversation. Check **Tools → Board** to see
    which board entry is selected.

### IRremote version/API

-   Installed library is IRremote **4.x** (compiler warnings identified
    the old API as 2.0-style and deprecated).

-   The older BrushBot sketch uses `#include <IRremote.h>`, `IRrecv`,
    `decode_results`, and `results.value`.

-   The new train project should use the IRremote 4.x API:

    ``` cpp
    #include <IRremote.hpp>
    IrReceiver.begin(D2, ENABLE_LED_FEEDBACK);

    if (IrReceiver.decode()) {
        uint8_t cmd = IrReceiver.decodedIRData.command;
        // handle command
        IrReceiver.resume();
    }
    ```

-   Do not compare the old 24-bit-style raw values directly with the new
    API's `decodedRawData`. The useful value for the current project is
    the 8-bit `decodedIRData.command`.

-   Compiler warnings from using the old API were warnings, not compile
    errors.

## 3. IR remote command codes

A diagnostic sketch using IRremote 4.x received NEC protocol data. When
the user pressed `0`, the output included:

``` text
Protocol: NEC
Command: 0x19
Address: 0x0
DecodedRawData: 0xE619FF00
```

A subsequent repeat frame showed `DecodedRawData: 0x0`. Use the command
byte for button matching.

The command codes recorded in the conversation are:

  Remote button     Command
  --------------- ---------
  0                  `0x19`
  1                  `0x45`
  2                  `0x46`
  3                  `0x47`
  4                  `0x44`
  5                  `0x40`
  6                  `0x43`
  7                  `0x07`
  8                  `0x15`
  9                  `0x09`
  `*`                `0x16`
  `#`                `0x0D`
  UP                 `0x18`
  RIGHT              `0x5A`
  LEFT               `0x0B`
  DOWN               `0x52`
  OK                 `0x1C`

These are command-byte values, not the old full/raw codes.

## 4. Header file

A proposed header file is named **`Louis_RCTrain.h`** and uses
command-style definitions:

``` cpp
#ifndef LOUIS_RCTRAIN_H
#define LOUIS_RCTRAIN_H

// NEC command bytes reported by IRremote 4.x
#define IR_CMD_0      0x19
#define IR_CMD_1      0x45
#define IR_CMD_2      0x46
#define IR_CMD_3      0x47
#define IR_CMD_4      0x44
#define IR_CMD_5      0x40
#define IR_CMD_6      0x43
#define IR_CMD_7      0x07
#define IR_CMD_8      0x15
#define IR_CMD_9      0x09

#define IR_CMD_STAR   0x16
#define IR_CMD_HASH   0x0D

#define IR_CMD_UP     0x18
#define IR_CMD_DOWN   0x52
#define IR_CMD_LEFT   0x0B
#define IR_CMD_RIGHT  0x5A
#define IR_CMD_OK     0x1C

#endif
```

The `IR_CMD_REPEAT` definition that appeared in an earlier draft was
only a placeholder (`0x00`) and should not be relied on as a verified
repeat command. IRremote 4.x provides repeat flags in its decoded data;
handle repeats deliberately if needed.

## 5. Agreed train controls

The user clarified the desired button functions:

  Button                     Function
  -------------------------- --------------------------
  UP                         Increase speed
  DOWN                       Decrease speed
  RIGHT                      Set direction to forward
  LEFT                       Set direction to reverse
  OK                         Stop immediately
  Number buttons, `*`, `#`   Unassigned for now

The train should retain its selected direction and speed until another
command changes them.

### Speed settings

The user requested PWM values rather than percentages:

-   Stopped: `0`
-   First UP press from stopped: `40`
-   Further UP presses: add `10`
-   Maximum speed: `200`
-   DOWN reduces by `10`; pressing DOWN at the minimum running speed
    (`40`) takes the speed to `0`.

Thus the intended speed sequence is:

`0 → 40 → 50 → 60 → ... → 200`

and decreasing reverses the sequence:

`200 → 190 → ... → 40 → 0`

The XIAO pins D6 and D7 were used successfully for motor direction and
are intended for PWM control.

## 6. Current motor-control sketch logic

The latest motor-control sketch used these settings:

``` cpp
#include <IRremote.hpp>
#include "Louis_RCTrain.h"

#define IRRCV_PIN D2

const int MOTOR_IN1 = D6;
const int MOTOR_IN2 = D7;

const int MIN_SPEED = 40;
const int MAX_SPEED = 200;
const int SPEED_STEP = 10;

int MotorSpeed = 0;
bool Forward = true;
```

Motor output logic:

-   Speed zero: write zero to both driver inputs.
-   Forward: PWM on IN1, zero on IN2.
-   Reverse: zero on IN1, PWM on IN2.

The loop reads `IrReceiver.decodedIRData.command` and applies the button
functions listed above.

**Safety/behaviour note:** The earlier sketch changes direction
immediately when LEFT or RIGHT is pressed, even if the motor is running.
A future improvement could stop briefly before reversing to reduce
mechanical and electrical stress. This has not yet been implemented.

## 7. Onboard RGB LED --- not yet working

Desired indication:

-   **Green** when the motor is moving forward.
-   **Blue** when moving backward.
-   **Red** when stopped.

An attempt was made using the Adafruit NeoPixel library and
`LED_BUILTIN`, but it did not work.

The user has an early Seeed XIAO RP2040 board marked
`Model: XIAO-RP2040`. The previous response suggested testing a
WS2812/NeoPixel on GPIO 12, but this pin has **not been verified** on
the user's board/core. The actual selected Arduino board package is also
unknown because both Seeed and Earle Philhower packages are installed.

Suggested next diagnostic steps:

1.  Check **Tools → Board** in Arduino IDE and record the exact selected
    board/core.
2.  Verify the onboard RGB LED pin and type for the early XIAO RP2040
    revision.
3.  Test the LED in a standalone sketch before integrating it into the
    train sketch.
4.  Once verified, update the LED according to `MotorSpeed` and
    `Forward`.

## 8. Current project status

### Confirmed working

-   XIAO RP2040 runs sketches and is programmed over USB-C.
-   IR receiver on D2 receives the remote's NEC commands.
-   IRremote 4.x reports the expected command byte for button `0`
    (`0x19`).
-   DRV8833 and motor wiring on D6/D7 and OUT1/OUT2 passed the
    forward/stop/reverse motor test.
-   The EEP jumper was open during the successful motor test.

### Still to verify / do

-   Confirm the exact selected RP2040 board package/board entry.
-   Confirm the full remote-button test using the `IR_CMD_*`
    definitions.
-   Test the combined IR + motor sketch with the requested speed steps
    and direction controls.
-   Resolve the onboard RGB LED pin/library configuration and add the
    green/blue/red indication.
-   Consider a controlled stop interval before reversing direction.
-   Leave number buttons, `*`, and `#` unassigned until the user
    specifies functions.

## 9. Development environment notes

-   Arduino IDE version: **2.3.10**.

-   Windows paths in compiler output included:

    `C:\Users\Owner\OneDrive\Arduino\sketches\Louis_RCTrain\Louis_RCTrain.ino`

    and the library folder:

    `C:\Users\Owner\OneDrive\Arduino\sketches\libraries\IRremote`

-   Keep `Louis_RCTrain.h` in the same sketch folder as
    `Louis_RCTrain.ino`, or in an appropriate Arduino library/include
    location.

-   Save the sketch and header file before closing Arduino IDE.
