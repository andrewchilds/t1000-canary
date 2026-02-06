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

namespace FaceDigital {
  char timeStr[TIME_STR_SIZE];

  float arrowRadius = 2;
  int graphTopYPos = 105;
  int graphBottomYPos = 230;

  int spinNumber = 0;
  int spinnerX = 167;
  int spinnerY = 17;

  bool bleIsRendered = false;
  bool batteryIconIsCharging = false;

  float scaleYPos(float value) {
    float cappedValue = capped(value, MIN_CGM_VALUE, chartHeight);

    return scaleLinear(cappedValue, MIN_CGM_VALUE, chartHeight, graphBottomYPos, graphTopYPos);
  }

  float scaleYPosCombined(float value) {
    float cappedValue = capped(value, MIN_CGM_VALUE, MAX_CGM_VALUE);

    // Interpolate between linear and logarithmic
    float linearScale = scaleLinear(cappedValue, MIN_CGM_VALUE, MAX_CGM_VALUE, graphBottomYPos, graphTopYPos);
    float logScale = scaleLogarithmic(cappedValue, MIN_CGM_VALUE, MAX_CGM_VALUE, graphTopYPos, graphBottomYPos);

    // 400 = 230
    // 40 = 105
    // 100 = 130
    logScale = graphBottomYPos - (logScale - graphTopYPos);

    // Blend the two scales, adjust the blending factor to tweak the curve
    float blendFactor = 0.33;  // 0.5 gives equal weight to both scales
    return (linearScale * (1 - blendFactor)) + (logScale * blendFactor);
  }

  void drawBgGraph() {
    float radius = 3;
    int leftPadding = 7;
    int dotSpacing = 7;
    int ageInSeconds = calculateLastCGMTimeDifferenceInSeconds();
    float ageOffset = (ageInSeconds / 60.0 / 5.0) * dotSpacing;

    for (int i = 0; i < 23; i++) {
      float x = leftPadding + (i * dotSpacing) - ageOffset;

      float v = bgValues[i];
      if (v > 1) {
        float y = scaleYPos(v);
        uint16_t color = v < 70 ? brightRed : TFT_WHITE;
        sprite.drawSpot(x, y, radius, color, 0x00FFFFFF);
      }
    }

    // draw 4 projection dots using average velocity, with each dot becoming wider and more faded out
    if (velocity != -999 && latestBg < chartHeight && latestBg > MIN_CGM_VALUE) {
      uint16_t color;
      int lowColor = 200;

      int blue = 240;
      int red = 180;
      float lineRadius = 1.5;
      float projectedX = leftPadding + (23 * dotSpacing) - ageOffset + 1;
      float projectedY;
      float distance = 4;
      float distanceInc = 2;
      float projectedBg = latestBg;

      for (int i = 0; i < 4; i++) {
        projectedBg += velocity;
        projectedY = scaleYPos(projectedBg);
        color = projectedBg < chartLowLine ? rgbColor(lowColor, 0, 0) : rgbColor(red, 0, blue);
        sprite.drawWedgeLine(projectedX, capped(projectedY - distance, MIN_CGM_VALUE, chartHeight), projectedX, capped(projectedY + distance, MIN_CGM_VALUE, chartHeight), lineRadius, lineRadius, color, 0x00FFFFFF);

        blue -= 40;
        red -= 40;
        lowColor -= 40;

        distance += distanceInc;
        distanceInc += 1;
        projectedX += dotSpacing;
        lineRadius -= 0.2;
      }
    }
  }

  void render() {
    isRendering = true;
    safePrintln("FaceDigital::render() started.");

    int topRow = 20;
    int bgRow = 76;
    int bottomRow = 257;

    sprite.fillSprite(TFT_BLACK);

    getLocalTimeStr(timeStr, sizeof(timeStr), timezoneOffset);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(TL_DATUM);
    int timeStrLength = sprite.drawString(timeStr, 24, topRow);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(lightGray);
    sprite.setTextDatum(TL_DATUM);
    sprite.drawString(getTodaysWeekdayAndDate(), 24 + timeStrLength + 12, topRow);

    sprite.loadFont(INTER_H1_FONT);
    uint16_t textColor = latestBg >= 70 || latestBg == 0 ? TFT_WHITE : brightRed;

    sprite.setTextColor(textColor);
    sprite.setTextDatum(ML_DATUM);

    String bgString = bgUnit(latestBg);
    if (latestBg == 0) {
      bgString = "...";
    } else if (latestBg < 40) {
      bgString = "LOW";
    } else if (latestBg >= 400) {
      bgString = "HIGH";
    }
    int bgStringLen = sprite.drawString(bgString, 23, bgRow);

    if (latestBg > 0) {
      drawArrow(trendNumber, 24 + bgStringLen + 24, bgRow - 5, arrowRadius);
    }

    if (abs(bgValues[22] - bgValues[21]) <= 99) {
      sprite.setTextDatum(ML_DATUM);
      sprite.loadFont(INTER_H3_FONT);
      sprite.setTextColor(lightGray);
      sprite.drawString(formatRoundedDifference(bgValues[22], bgValues[21]), 24 + bgStringLen + 24 + 25, bgRow - 3);
    }

    sprite.loadFont(INTER_BODY_FONT);
    sprite.setTextColor(darkGray);
    sprite.setTextDatum(ML_DATUM);

    // Draw "now" vertical line
    int nowPos = 160;
    sprite.drawLine(nowPos, graphTopYPos + 5, nowPos, graphBottomYPos - 5, darkGray);

    sprite.drawString(bgUnit(chartHighLine), 202, scaleYPos(chartHighLine) + 2);
    sprite.drawLine(0, scaleYPos(chartHighLine), 195, scaleYPos(chartHighLine), softYellow);

    sprite.drawString(bgUnit(chartLowLine), 202, scaleYPos(chartLowLine) + 2);
    sprite.drawLine(0, scaleYPos(chartLowLine), 195, scaleYPos(chartLowLine), softRed);

    drawRunningIcon(22, bottomRow - 13, softBlue);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(softBlue);
    sprite.setTextDatum(ML_DATUM);
    sprite.drawString(formatStepCount(totalStepsForToday), 48, bottomRow);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(MR_DATUM);
    sprite.drawString(formatLastReadingTime(lastCGMTime), 214, bottomRow);

    drawBgGraph();

    drawBatteryIcon(196, 20, TFT_WHITE, TFT_BLACK);

    sprite.pushSprite(0, 0);
    safePrintln("FaceDigital::render() complete.");
    isRendering = false;
  }

  void reRender() {
    if (isRendering == true) {
      return;
    }

    bool hasRendered = false;
    bool charging = isCharging();

    if (charging && !batteryIconIsCharging) {
      safePrintln("Battery is charging, rendering icon...");
      batteryIconIsCharging = true;
      render();
      delay(20);
      hasRendered = true;
    } else if (!charging && batteryIconIsCharging) {
      safePrintln("Battery is not charging, rendering icon...");
      batteryIconIsCharging = false;
      render();
      delay(20);
      hasRendered = true;
    }

    if (!hasRendered) {
      char newTimeStr[TIME_STR_SIZE];
      getLocalTimeStr(newTimeStr, sizeof(newTimeStr), timezoneOffset);
      bool timeHasChanged = strcmp(timeStr, newTimeStr) != 0;

      if (timeHasChanged == true) {
        safePrintln("Time has changed, re-rendering...");
        render();
        delay(20);
      }
    }

    if (bluetoothIsActive == true) {
      safePrintln("Bluetooth is active, rendering icon...");
      drawSpinner(spinnerX, spinnerY, spinNumber, TFT_WHITE, darkGray);
      spinNumber = (spinNumber + 1) % 8;
      bleIsRendered = true;
    } else if (bluetoothIsActive == false && bleIsRendered == true) {
      safePrintln("Bluetooth is inactive, clearing icon...");
      hideSpinner(spinnerX, spinnerY);
      spinNumber = 0;
      bleIsRendered = false;
    }
  }
}
