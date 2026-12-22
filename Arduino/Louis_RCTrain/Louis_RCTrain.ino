#include <IRremote.hpp>
#include "Louis_RCTrain.h"

#define IRRCV_PIN D2

#include <Adafruit_NeoPixel.h>

#define LED_POWER 11
#define LED_PIN 12
#define NUM_PIXELS 1

Adafruit_NeoPixel pixel(NUM_PIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);

const int MOTOR_IN1 = D6;
const int MOTOR_IN2 = D7;

// Speed settings
const int MIN_SPEED = 40;
const int MAX_SPEED = 200;
const int SPEED_STEP = 10;

// State
int MotorSpeed = 0;      // PWM value 0..200
bool Forward = true;

void updateLED()
{
  if (MotorSpeed == 0)
  {
    // Red = stopped
    pixel.setPixelColor(0, pixel.Color(40, 0, 0));
  }
  else if (Forward)
  {
    // Green = forward
    pixel.setPixelColor(0, pixel.Color(0, 40, 0));
  }
  else
  {
    // Blue = reverse
    pixel.setPixelColor(0, pixel.Color(0, 0, 40));
  }

  pixel.show();
}

// ---------------- Motor Control ----------------

void updateMotor()
{
  if (MotorSpeed == 0)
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

void printStatus()
{
  Serial.print("Direction: ");
  Serial.print(Forward ? "Forward" : "Reverse");

  Serial.print("   PWM: ");
  Serial.println(MotorSpeed);
}

// ---------------- Setup ----------------

void setup()
{
  Serial.begin(115200);

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  pinMode(LED_POWER, OUTPUT);
  digitalWrite(LED_POWER, HIGH);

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

// ---------------- Main Loop ----------------

void loop()
{
  if (IrReceiver.decode())
  {
    uint8_t cmd = IrReceiver.decodedIRData.command;

    switch (cmd)
    {
      case IR_CMD_UP:

        if (MotorSpeed == 0)
          MotorSpeed = MIN_SPEED;
        else if (MotorSpeed < MAX_SPEED)
        {
          MotorSpeed += SPEED_STEP;
          if (MotorSpeed > MAX_SPEED)
            MotorSpeed = MAX_SPEED;
        }
        break;

      case IR_CMD_DOWN:

        if (MotorSpeed <= MIN_SPEED)
          MotorSpeed = 0;
        else
          MotorSpeed -= SPEED_STEP;

        break;

      case IR_CMD_RIGHT:
        Forward = true;
        break;

      case IR_CMD_LEFT:
        Forward = false;
        break;

      case IR_CMD_OK:
        MotorSpeed = 0;
        break;
    }

  updateMotor();
  updateLED();
  printStatus();

    IrReceiver.resume();
  }
}