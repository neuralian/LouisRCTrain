#include <Arduino.h>
#include <IRremote.hpp>
#include <Adafruit_NeoPixel.h>

#include "Louis_RCTrain.h"

#define IRRCV_PIN D2
#define LED_POWER 11
#define LED_PIN 12
#define NUM_PIXELS 1

const int POWER_LED = D3;   // red through-hole LED, always on (power indicator)

const int MOTOR_IN1 = D6;
const int MOTOR_IN2 = D7;

// Buzzer across the DRV8833's second H-bridge: IN3/IN4 in, OUT3/OUT4 to the buzzer.
const int BUZZER_IN3 = D4;
const int BUZZER_IN4 = D5;
const int WHISTLE_HZ = 1700;   // buzzer is loudest at 2000 (sweep test); lower is deeper but quieter
const unsigned long WHISTLE_MS = 700;       // length of the first toot
const unsigned long WHISTLE2_MS = 1400;     // length of the second toot
const unsigned long WHISTLE_GAP_MS = 250;   // silence between the two toots
const unsigned long WHISTLE_RAMP_MS = 500;  // ramp-in time at the start of each toot
const unsigned long WHISTLE_FALL_MS = 100;  // ramp-out time at the end of each toot
const float WHISTLE_MIN_VOLUME = 0.01f;      // quietest volume at start and end (1.0 = full)
const float WHISTLE_MAX_VOLUME = 0.8f;      // loudest volume (1.0 = full)
const int WHISTLE_STEPS = 16;               // steps per cycle of the sine drive
const int WHISTLE_PWM_HZ = 25000;           // volume chopping rate; also the motor's PWM rate (global)
const float WHISTLE_WOBBLE_HZ = 8;     // vibrato depth, +/- Hz (0 = steady note)
const float WHISTLE_WOBBLE_RATE = 0.05f; // vibrato speed, radians per ms (0.03 is about 5 per second)

const int MIN_SPEED = 100;
const int MAX_SPEED = 180;
const int SPEED_STEP = 70;

int MotorSpeed = 0;
bool Forward = true;

Adafruit_NeoPixel pixel(NUM_PIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);

void updateLED()
{
    if (MotorSpeed == 0)
    {
        pixel.setPixelColor(0, pixel.Color(40, 0, 0));
    }
    else if (Forward)
    {
        pixel.setPixelColor(0, pixel.Color(0, 40, 0));
    }
    else
    {
        pixel.setPixelColor(0, pixel.Color(0, 0, 40));
    }

    pixel.show();
}

// Reversing while moving: stop the motor for a moment first (non-blocking, so the
// whistle and the remote keep working during the pause).
const unsigned long REVERSE_PAUSE_MS = 500;
bool reversePause = false;
unsigned long reversePauseEnd = 0;

void setDirection(bool forward)
{
    if (forward != Forward && MotorSpeed > 0)
    {
        reversePause = true;
        reversePauseEnd = millis() + REVERSE_PAUSE_MS;
    }
    Forward = forward;
}

void updateMotor()
{
    if (MotorSpeed == 0 || reversePause)
    {
        analogWrite(MOTOR_IN1, 0);
        analogWrite(MOTOR_IN2, 0);
        return;
    }

    if (Forward)
    {
        analogWrite(MOTOR_IN1, MotorSpeed);
        analogWrite(MOTOR_IN2, 0);
    }
    else
    {
        analogWrite(MOTOR_IN1, 0);
        analogWrite(MOTOR_IN2, MotorSpeed);
    }
}

// Whistle: non-blocking, started by the STAR button.
// A steady note with slight vibrato, so it sounds more like a whistle than a beep.
bool whistling = false;
unsigned long whistleStart = 0;
unsigned long nextToggle = 0;
int buzzerPhase = 0;                 // step within the sine cycle, 0 .. WHISTLE_STEPS-1
float sineTable[WHISTLE_STEPS];      // one cycle of sine, filled in setup() (sin() is slow here)

void buzzerOff()
{
    analogWrite(BUZZER_IN3, 0);
    analogWrite(BUZZER_IN4, 0);
    buzzerPhase = 0;
}

void startWhistle()
{
    whistling = true;
    whistleStart = millis();
}

void updateWhistle()
{
    if (!whistling)
    {
        return;
    }

    // Double toot: toot, gap, toot. tootStart2 is when the second toot begins.
    const unsigned long tootStart2 = WHISTLE_MS + WHISTLE_GAP_MS;
    const unsigned long elapsed = millis() - whistleStart;
    if (elapsed >= tootStart2 + WHISTLE2_MS)
    {
        buzzerOff();
        whistling = false;
        return;
    }
    if (elapsed >= WHISTLE_MS && elapsed < tootStart2)
    {
        buzzerOff();   // gap
        return;
    }
    // Time within the current toot
    const bool first = elapsed < WHISTLE_MS;
    const unsigned long t = first ? elapsed : elapsed - tootStart2;
    const unsigned long tootLen = first ? WHISTLE_MS : WHISTLE2_MS;

    // Toggle the pin directly (tone() gave only a hiss on this buzzer).
    // loop() runs far faster than the half period, so this is called often enough.
    const unsigned long now = micros();
    if ((long)(now - nextToggle) < 0)
    {
        return;
    }

    // Pitch: base pitch with slight vibrato (constant otherwise).
    const float freq = WHISTLE_HZ + WHISTLE_WOBBLE_HZ * sin(t * WHISTLE_WOBBLE_RATE);

    // Volume: swell in over WHISTLE_RAMP_MS and fade out over the last WHISTLE_FALL_MS.
    // The note is always a full-width square wave, so its tone doesn't change with volume.
    // Volume is set by chopping the drive with fast hardware PWM (WHISTLE_PWM_HZ, inaudible).
    const float ramp = (t < WHISTLE_RAMP_MS) ? (float)t / WHISTLE_RAMP_MS : 1.0f;
    const unsigned long left = tootLen - t;
    const float fall = (left < WHISTLE_FALL_MS) ? (float)left / WHISTLE_FALL_MS : 1.0f;
    const float level = (ramp < fall) ? ramp : fall;
    const float volume = WHISTLE_MIN_VOLUME + (WHISTLE_MAX_VOLUME - WHISTLE_MIN_VOLUME) * level;
    const int drive = (int)(255.0f * volume);

    // The buzzer is driven across the DRV8833's second H-bridge (BTL), so it sees +V then -V,
    // twice the swing of a single-ended drive. Each half period swaps which pin is driven.
    // The wave is a sine, stepped WHISTLE_STEPS times per cycle (a square wave sounded fuzzy).
    // The sign of the sine picks which pin is driven; its size sets the PWM duty.
    const float s = sineTable[buzzerPhase];
    const int level255 = (int)(fabsf(s) * drive);
    if (s >= 0)
    {
        analogWrite(BUZZER_IN3, level255);
        analogWrite(BUZZER_IN4, 0);
    }
    else
    {
        analogWrite(BUZZER_IN3, 0);
        analogWrite(BUZZER_IN4, level255);
    }
    buzzerPhase = (buzzerPhase + 1) % WHISTLE_STEPS;
    nextToggle = now + (unsigned long)(1000000.0f / freq / WHISTLE_STEPS);
}

void printStatus()
{
    Serial.print("Direction: ");
    Serial.print(Forward ? "Forward" : "Reverse");
    Serial.print("   PWM: ");
    Serial.println(MotorSpeed);
}

void setup()
{
    Serial.begin(115200);

    analogWriteFreq(WHISTLE_PWM_HZ);   // global: motor and buzzer PWM

    for (int i = 0; i < WHISTLE_STEPS; i++)
    {
        sineTable[i] = sinf(2.0f * PI * i / WHISTLE_STEPS);
    }

    pinMode(MOTOR_IN1, OUTPUT);
    pinMode(MOTOR_IN2, OUTPUT);
    pinMode(BUZZER_IN3, OUTPUT);
    pinMode(BUZZER_IN4, OUTPUT);
    buzzerOff();

    pinMode(LED_POWER, OUTPUT);
    digitalWrite(LED_POWER, HIGH);

    pinMode(POWER_LED, OUTPUT);
    digitalWrite(POWER_LED, HIGH);

    pixel.begin();
    pixel.setBrightness(50);
    pixel.clear();
    pixel.show();

    updateMotor();
    updateLED();

    IrReceiver.begin(IRRCV_PIN, ENABLE_LED_FEEDBACK);

    Serial.println("Louis RC Train Ready");
    printStatus();
}

void loop()
{
    updateWhistle();

    if (reversePause && (long)(millis() - reversePauseEnd) >= 0)
    {
        reversePause = false;
        updateMotor();
    }

    if (!IrReceiver.decode())
    {
        return;
    }

    if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT)
    {
        IrReceiver.resume();
        return;
    }

    const uint8_t cmd = IrReceiver.decodedIRData.command;

    switch (cmd)
    {
    case IR_CMD_UP:
        if (MotorSpeed == 0)
        {
            MotorSpeed = MIN_SPEED;
        }
        else if (MotorSpeed < MAX_SPEED)
        {
            MotorSpeed += SPEED_STEP;
            if (MotorSpeed > MAX_SPEED)
            {
                MotorSpeed = MAX_SPEED;
            }
        }
        break;

    case IR_CMD_DOWN:
        if (MotorSpeed <= MIN_SPEED)
        {
            MotorSpeed = 0;
        }
        else
        {
            MotorSpeed -= SPEED_STEP;
        }
        break;

    case IR_CMD_RIGHT:
        setDirection(true);
        break;

    case IR_CMD_LEFT:
        setDirection(false);
        break;

    case IR_CMD_OK:
        MotorSpeed = 0;
        break;

    case IR_CMD_STAR:
        startWhistle();
        break;
    }

    // Diagnostic: show which button code arrived
    Serial.print("Cmd: 0x");
    Serial.print(cmd, HEX);
    Serial.print((IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT) ? " (repeat)   " : "   ");

    updateMotor();
    updateLED();
    printStatus();
    IrReceiver.resume();
}
