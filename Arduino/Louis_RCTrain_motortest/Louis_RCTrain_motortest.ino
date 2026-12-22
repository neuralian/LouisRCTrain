const int MOTOR_IN1 = D6;
const int MOTOR_IN2 = D7;

#include <Adafruit_NeoPixel.h>

#define LED_PIN LED_BUILTIN
#define NUM_PIXELS 1

Adafruit_NeoPixel pixels(NUM_PIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);

void updateLED()
{
  if (MotorSpeed == 0)
  {
    // Red = stopped
    pixels.setPixelColor(0, pixels.Color(40, 0, 0));
  }
  else if (Forward)
  {
    // Green = forward
    pixels.setPixelColor(0, pixels.Color(0, 40, 0));
  }
  else
  {
    // Blue = reverse
    pixels.setPixelColor(0, pixels.Color(0, 0, 40));
  }

  pixels.show();
}

void setup() {

  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  pixels.begin();
  pixels.clear();
  pixels.show();
}

void loop() {

  // Forward
  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);
  delay(2000);

  // Stop
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
  delay(1000);

  // Reverse
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, HIGH);
  delay(2000);

  // Stop
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
  delay(1000);
}