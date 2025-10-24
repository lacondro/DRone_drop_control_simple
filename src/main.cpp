#include "sbus.h"
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

#define SBUS_PIN 2  // D2
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver(0x40);

// Constants
const int NUM_SERVOS = 6;
const int SBUS_LOW = 1200;
const int SBUS_HIGH = 1800;

// Global variables
bool servoStates[NUM_SERVOS] = {false}; // false = closed, true = open
int currentServo = 0; // for single mode

int last_sbus_values[16] = {1500};  // 기본값을 1500으로 설정
SBUS sbus;

int getSBUS(int channel) {
  if (!sbus.waitFrame()) {
    // Serial.println("Timeout!");
    return last_sbus_values[channel];  // 신호가 끊겼을 경우 이전 값 유지
  }

  if (sbus.signalLossActive() || sbus.failsafeActive()) {
    // Serial.println("SIGNAL LOSS OR FAILSAFE ACTIVE");
    return last_sbus_values[channel];  // 신호 손실 시 이전 값 반환
  }

  last_sbus_values[channel] = sbus.getChannel(channel);
  return last_sbus_values[channel];

}

void openServo(int servo) {
  pwm.writeMicroseconds(servo, 1050);
}

void closeServo(int servo) {
  pwm.writeMicroseconds(servo, 1690);
}

void setup() {
  sbus.begin(SBUS_PIN, sbusBlocking);

  pwm.begin();
  pwm.setPWMFreq(50);

  // Serial.begin(9600);
  delay(100);
}

void loop() {
  int mode_switch = getSBUS(9);
  bool buttonA = getSBUS(6) > SBUS_HIGH;
  bool buttonB = getSBUS(8) > SBUS_HIGH;

  // Only act when both buttons are pressed
  if (buttonA && buttonB) {
    // Disarm mode: toggle all servos
    if (mode_switch < SBUS_LOW) {
      bool newState = !servoStates[0]; // Determine new state from the first servo
      for (int i = 0; i < NUM_SERVOS; i++) {
        if (newState) {
          openServo(i * 2);
        } else {
          closeServo(i * 2);
        }
        servoStates[i] = newState;
      }
    }
    // Single mode: open one servo at a time
    else if (mode_switch > SBUS_LOW && mode_switch < SBUS_HIGH) {
      openServo(currentServo * 2);
      servoStates[currentServo] = true;
      currentServo = (currentServo + 1) % NUM_SERVOS; // Move to next servo, wrap around
    }
    // All mode: open all servos
    else if (mode_switch > SBUS_HIGH) {
      for (int i = 0; i < NUM_SERVOS; i++) {
        openServo(i * 2);
        servoStates[i] = true;
      }
    }

    // Simple debounce to prevent multiple triggers
    delay(200);
  }
}
