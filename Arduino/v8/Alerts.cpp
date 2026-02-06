#include <Arduino.h>
#include <vector>

#include "Alerts.h"
#include "Dates.h"
#include "Haptics.h"
#include "Globals.h"
#include "PrintUtils.h"
#include "Utils.h"

bool isUrgentLowBg(std::vector<float> bgArray) {
  float currentBg = bgArray[0];
  // float prevBg = bgArray[1];

  return currentBg > 0 && currentBg <= urgentLowThreshold;
}

bool isUrgentLowSoon(std::vector<float> bgArray) {
  float currentBg = bgArray[0];

  safePrint("Current BG = ");
  safePrintln(currentBg);
  safePrint("Velocity = ");
  safePrintln(velocity);

  // Velocity will be -999 if we weren't able to calculate it.
  if (velocity == -999) {
    return false;
  }

  float forecastBg = currentBg + (velocity * 4);
  safePrint("Forecast BG = ");
  safePrintln(forecastBg);

  // return true if the currentBg minus the velocity * 4 (so 20 minutes from now) is less than the threshold:
  return forecastBg < urgentLowSoonThreshold;
}

bool sensorIsOutOfRange(std::vector<float> bgArray) {
  if (bgArray.size() < sensorOutOfRangeDuration) {
    return false;
  }

  for (size_t i = 0; i < sensorOutOfRangeDuration; i++) {
    if (bgArray[i] != 0) {
      return false;
    }
  }

  return true;
}

bool hasHighBg(std::vector<float> bgArray) {
  if (bgArray.size() < highBgDuration) {
    return false;
  }

  for (size_t i = 0; i < highBgDuration; i++) {
    if (bgArray[i] <= highBgThreshold) {
      return false;
    }
  }

  return true;
}

// void turnOnDisplay() {
//   if (!displayIsOn) {
//     safePrintln("Display is off, turning on...");
//     Display::init();
//     Display::renderCurrentFace();
//     Display::fadeIn();
//     displayTurnOffTime = millis() + 9000;
//   }
// }

bool isOkToAlert(int repeatTimeInMinutes, time_t lastAlertTime) {
  if (lastAlertTime == 0) {
    return true;
  }

  int repeatTimeInSeconds = repeatTimeInMinutes * 60;
  return calculateSecondsAwayFromNow(lastAlertTime) > repeatTimeInSeconds;
}

void handleAlerts(std::vector<float> bgArray) {
  safePrintln("Handling alerts...");

  std::vector<float> fixedBgArray = fillInMissingValues(bgArray);

  if (isUrgentLowBg(fixedBgArray) && urgentLowIsActive == true) {
    safePrintln("Urgent Low!");
    if (isOkToAlert(urgentLowRepeat, lastUrgentLowAlertTime)) {
      Haptics::playUrgentLowAlarm();
      lastUrgentLowAlertTime = getNow();
      // We don't want to turn on the display - the user should be able to decide if they want to wake up the display or not.
      // turnOnDisplay();

      // return so we don't play the urgent low soon alarm if we're already playing the urgent low alarm.
      return;
    }
  }

  if (isUrgentLowSoon(fixedBgArray) && urgentLowSoonIsActive == true) {
    safePrintln("Low Soon!");
    if (isOkToAlert(urgentLowSoonRepeat, lastUrgentLowSoonAlertTime)) {
      Haptics::playUrgentLowSoonAlarm();
      lastUrgentLowSoonAlertTime = getNow();
      // We don't want to turn on the display - the user should be able to decide if they want to wake up the display or not.
      // turnOnDisplay();
      return;
    }
  }

  if (sensorIsOutOfRange(fixedBgArray) && sensorOutOfRangeIsActive == true) {
    safePrintln("Sensor is out of range!");
    if (isOkToAlert(sensorOutOfRangeRepeat, lastSensorOutOfRangeAlertTime)) {
      Haptics::playNoDataAlarm();
      lastSensorOutOfRangeAlertTime = getNow();
      // We don't want to turn on the display - the user should be able to decide if they want to wake up the display or not.
      // turnOnDisplay();
      return;
    }
  }

  if (hasHighBg(fixedBgArray) && highBgIsActive == true) {
    safePrintln("High BG!");
    if (isOkToAlert(highBgRepeat, lastHighBgAlertTime)) {
      Haptics::playHighAlarm();
      lastHighBgAlertTime = getNow();
      // We don't want to turn on the display - the user should be able to decide if they want to wake up the display or not.
      // turnOnDisplay();
      return;
    }
  }
}
