#include <Arduino.h>

#include "BatteryUtils.h"
#include "PrintUtils.h"
#include "Globals.h"
#include "Utils.h"

int getAveragedVoltage() {
  int adcValue = 0;
  int readingCount = 5; // TBD if this is the right amount of readings

  for (int i = 0; i < readingCount; i++) {
    adcValue += analogRead(VOLTAGE_MONITOR_PIN);
    delay(2); // TBD if this is the right amount of delay
  }

  return adcValue / readingCount;
}

/*
float convertToVoltage(int adcValue) {
  // Resistors = 220k over 100k
  // = max 2.8v to ADC
  // = 13uA power draw

  // 4095 = fully charged?
  // 1600 seems to be 4.2v, unplugged on battery power
  // At around 1200, battery starts to freefall rapidly down to 1000.

  // float maxAdcValue = 4095.0;
  // float adcRatio = adcValue / maxAdcValue;

  float cappedValue = capped(adcValue, 1200, 1600);

  return scaleLinear(cappedValue, 1200, 1600, 3.6, 4.2);
}
*/

int getBatteryLevel() {
  int level;

  if (averagedVoltage > 1450) {
    level = 4;
  } else if (averagedVoltage > 1380) {
    level = 3;
  } else if (averagedVoltage > 1300) {
    level = 2;
  } else if (averagedVoltage > 1200) {
    level = 1;
  } else {
    level = 0;
  }

  safePrint("Battery level: ");
  safePrintln(level);

  return level;
}

bool isCharging() {
  return digitalRead(CHARGING_PIN) == LOW;
}

bool isPluggedIn() {
  // return true if isCharging is true, or raw ADC value is 4095.
  return isCharging() || averagedVoltage == 4095.0;
}
