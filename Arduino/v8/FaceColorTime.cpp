#include <Arduino.h>
#include <TFT_eSPI.h>

#include "BatteryUtils.h"
#include "Color.h"
#include "Dates.h"
#include "Display.h"
#include "Globals.h"
#include "Fonts.h"
#include "PrintUtils.h"
#include "SleepUtils.h"
#include "Utils.h"

namespace FaceColorTime {
  char timeStr[TIME_STR_SIZE];

  int graphTopYPos = 50;
  int graphBottomYPos = 170;

  int spinNumber = 0;
  int spinnerX = 167;
  int spinnerY = 17;

  bool bleIsRendered = false;
  bool batteryIconIsCharging = false;

  float scaleYPos(float value) {
    float cappedValue = capped(value, MIN_CGM_VALUE, chartHeight);

    return scaleLinear(cappedValue, MIN_CGM_VALUE, chartHeight, graphBottomYPos, graphTopYPos);
  }

  void render() {
    isRendering = true;
    getLocalTimeStr(timeStr, sizeof(timeStr), timezoneOffset);
    safePrintln("FaceColorTime::render() started.");

    sprite.fillSprite(TFT_BLACK);

    String lastReadingTime = formatLastReadingTime(lastCGMTime);

    // Current date:
    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(ML_DATUM);
    sprite.drawString(getTodaysDateString(), 28, 32);

    int lengthOfTimeStr = strlen(timeStr);
    int charY = 0;
    int tIndex = 0;
    int letterSpacing = 3;
    uint16_t charColor;

    int charWidths[lengthOfTimeStr];
    int totalCharWidth = 0;

    sprite.loadFont(POETSEN_REGULAR_86);
    sprite.setTextDatum(TL_DATUM);

    // Determine the width of each character in the time string
    for (int i = 23 - lengthOfTimeStr; i < 23; i++) {
      char timeChar = timeStr[tIndex];
      int w = sprite.drawString(String(timeChar), 500, 500, TFT_BLACK);
      charWidths[tIndex] = (w + letterSpacing);
      totalCharWidth += (w + letterSpacing);
      tIndex += 1;
      // safePrintln("Char: " + String(timeChar) + ", width: " + String(w));
    }

    int charX = round(121 - (totalCharWidth / 2));

    tIndex = 0;
    for (int i = 23 - lengthOfTimeStr; i < 23; i++) {
      float v = bgValues[i];
      char timeChar = timeStr[tIndex];

      if (v > 1 && lastReadingTime != "No Data") {
        charColor = getGradientColorAsInt(v);
        charY = scaleYPos(v);
      } else {
        charColor = TFT_WHITE;
        charY = 110;
      }

      if (timeChar == ':') {
        charY -= 8;
      }
      sprite.setTextColor(charColor);
      sprite.drawString(String(timeChar), charX, charY);
      // sprite.drawRect(charX, charY, charWidths[tIndex], 80, charColor);
      // safePrintln("Char: " + String(timeChar) + ", x: " + String(charX) + ", y: " + String(charY));

      if (timeChar == ':') {
        charY += 8;
      }
      charX += charWidths[tIndex];
      tIndex += 1;
    }

    // Last reading time:
    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(MR_DATUM);
    sprite.drawString(lastReadingTime, 210, 258);

    // Step count:
    drawRunningIcon(22, 245, lightGray);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(lightGray);
    sprite.setTextDatum(ML_DATUM);
    sprite.drawString(formatStepCount(totalStepsForToday), 48, 258);

    drawBatteryIcon(196, 20, TFT_WHITE, TFT_BLACK);

    sprite.pushSprite(0, 0);
    safePrintln("FaceColorTime::render() finished.");
    isRendering = false;
  }

  void reRender() {
    if (isRendering == true) {
      return;
    }

    bool hasRendered = false;
    bool charging = isCharging();

    if (charging && !batteryIconIsCharging) {
      batteryIconIsCharging = true;
      render();
      hasRendered = true;
      delay(20);
    } else if (!charging && batteryIconIsCharging) {
      batteryIconIsCharging = false;
      render();
      hasRendered = true;
      delay(20);
    }

    if (!hasRendered) {
      char newTimeStr[TIME_STR_SIZE];
      getLocalTimeStr(newTimeStr, sizeof(newTimeStr), timezoneOffset);
      bool timeHasChanged = strcmp(timeStr, newTimeStr) != 0;
      // safePrintln(String(timeStr));
      // safePrintln(String(newTimeStr));

      if (timeHasChanged == true) {
        render();
        delay(20);
      }
    }

    if (bluetoothIsActive == true) {
      // safePrintln("Bluetooth is active, rendering icon...");
      drawSpinner(spinnerX, spinnerY, spinNumber, TFT_WHITE, darkGray);
      spinNumber = (spinNumber + 1) % 8;
      bleIsRendered = true;
    } else if (bluetoothIsActive == false && bleIsRendered == true) {
      // safePrintln("Bluetooth is inactive, clearing icon...");
      hideSpinner(spinnerX, spinnerY);
      spinNumber = 0;
      bleIsRendered = false;
    }
  }
}
