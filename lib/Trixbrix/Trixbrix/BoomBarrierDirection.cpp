#include "Trixbrix/BoomBarrierDirection.h"
#include <EEPROM.h>

// Barriers built mirrored (left-hand traffic) turn the servo's movement around, so the servo has to turn the other way.
// The user chooses the direction by holding ONE button while plugging the power in, until both leds blink:
//   left button  - standard direction, 2 blinks
//   right button - reversed direction, 4 blinks
// Only the angles of servo2 depend on it; signal leds, detectors and switch servos do not.

//////////////////////////////////////// ONE BUTTON HELD ////////////////////////////////////////

static bool onlyOnePressed(int button, int otherButton) {
  return !digitalRead(button) && digitalRead(otherButton);
}

static bool heldAtPowerOn(int button, int otherButton) {
  unsigned long start = millis();

  while(millis() - start < BARRIER_DIRECTION_HOLD_MS) {
      if(!onlyOnePressed(button, otherButton)) return false;
  }
  return true;
}

//////////////////////////////////////// CHOOSE AND SAVE DIRECTION ////////////////////////////////////////

static void chooseDirection(enum boom_barrier_direction direction, char blinks) {
  boomBarrierDirection = direction;
  EEPROM.update(EEPROM_ADDRESS_BARRIER_DIRECTION, (uint8_t)direction);

  digitalWrite(LED_PCB1, HIGH);
  digitalWrite(LED_PCB2, HIGH);
  delay(500);
  bothLedBlink(blinks);

  // a button still pressed in loop() would move the barriers at once; the timeout is for a button that got stuck
  unsigned long start = millis();
  while((!digitalRead(BUTTON_LEFT) || !digitalRead(BUTTON_RIGHT)) &&
        millis() - start < BARRIER_DIRECTION_RELEASE_TIMEOUT_MS) {}
  delay(50); // contact bounce

  digitalWrite(LED_PCB1, LOW);
  digitalWrite(LED_PCB2, LOW);
}

//////////////////////////////////////// INIT ////////////////////////////////////////

void boomBarrierDirectionInit(void) {
  boomBarrierDirection =
    EEPROM.read(EEPROM_ADDRESS_BARRIER_DIRECTION) == reversed_direction ? reversed_direction : standard_direction;

  // right after power-on a pin may still read low before its pull-up settles; with no button pressed nothing is delayed
  if(!digitalRead(BUTTON_LEFT) || !digitalRead(BUTTON_RIGHT)) delay(50);

  if(heldAtPowerOn(BUTTON_LEFT, BUTTON_RIGHT)) chooseDirection(standard_direction, 2);
  else if(heldAtPowerOn(BUTTON_RIGHT, BUTTON_LEFT)) chooseDirection(reversed_direction, 4);
}

//////////////////////////////////////// SERVO ANGLE ////////////////////////////////////////

int boomBarrierAngle(enum boom_barrier_position position) {
  if(boomBarrierDirection == reversed_direction)
    return position == closed ? SERVO2_REVERSED_RIGHT_CLICK : SERVO2_REVERSED_LEFT_CLICK;

  return position == closed ? SERVO2_RIGHT_CLICK : SERVO2_LEFT_CLICK;
}
