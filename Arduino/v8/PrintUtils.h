#ifndef PRINT_UTILS_H
#define PRINT_UTILS_H

#include <Arduino.h>

#include "BatteryUtils.h"
#include "Globals.h"

template<typename T>
void safePrint(const T &x) {
  unsigned long now = millis();
  if (!problemWithSerial && useSerial && isPluggedIn() && Serial) {
    Serial.print(x);
    if (millis() - now > 50) {
      problemWithSerial = true;
    }
  }
}

template<typename T>
void safePrintln(const T &x) {
  unsigned long now = millis();
  if (!problemWithSerial && useSerial && isPluggedIn() && Serial) {
    Serial.println(x);
    if (millis() - now > 50) {
      problemWithSerial = true;
    }
  }
}

#endif // PRINT_UTILS_H
