#include <IRremote.hpp>

#define IRRCV_PIN D2

#include "Black_IR_Remote_codes.h"

void setup() {
  Serial.begin(115200);
  IrReceiver.begin(IRRCV_PIN, ENABLE_LED_FEEDBACK);

  Serial.println("IR Ready (Command mode)");
}

void loop() {

  if (IrReceiver.decode()) {

    uint8_t cmd = IrReceiver.decodedIRData.command;

    switch (cmd) {

      case 0x19:
        Serial.println("Button 0");
        break;

      case 0x45:
        Serial.println("Button 1");
        break;

      case 0x46:
        Serial.println("Button 2");
        break;

      case 0x47:
        Serial.println("Button 3");
        break;

      case 0x44:
        Serial.println("Button 4");
        break;

      case 0x40:
        Serial.println("Button 5");
        break;

      case 0x43:
        Serial.println("Button 6");
        break;

      case 0x07:
        Serial.println("Button 7");
        break;

      case 0x15:
        Serial.println("Button 8");
        break;

      case 0x09:
        Serial.println("Button 9");
        break;

      default:
        Serial.print("Unknown command: 0x");
        Serial.println(cmd, HEX);
        break;
    }

    IrReceiver.resume();
  }
}