#include <Arduino.h>
#include <TFT_eSPI.h>

#include "BatteryUtils.h"
#include "Color.h"
#include "Display.h"
#include "Dates.h"
#include "Globals.h"
#include "Fonts.h"
#include "PrintUtils.h"
#include "SleepUtils.h"
#include "Utils.h"

struct Star {
  float x;
  float y;
  int velocity;
  float size;
  uint16_t color;
};

namespace FaceCaterpillar {
  bool isBlinking = false;
  bool didInitStars = false;
  int lastSecond;

  uint16_t timeShadow = rgbColor(100, 100, 100);

  int graphTopYPos = 70;
  int graphBottomYPos = 220;

  float dotRadius = 20;
  int pupilRadius = 6;
  int eyeRadius = 9;

  int spinNumber = 0;
  int spinnerX = 167;
  int spinnerY = 17;

  bool bleIsRendered = false;
  bool batteryIconIsCharging = false;

  unsigned long nextBlinkTime = 0;

  const int starCount = 50;
  Star stars[starCount];

  void initStars() {
    uint16_t colors[7] = {TFT_WHITE, lightGray, mediumGray, darkGray, softYellow, softBlue, softPurple};

    for (int i = 0; i < starCount; i++) {
      stars[i].x = random(10, 230);
      stars[i].y = random(50, 250);
      stars[i].size = random(0.8, 2.5);
      stars[i].color = colors[random(0, 7)];
      stars[i].velocity = random(1, 2);
    }
  }

  void drawStars() {
    for (int i = 0; i < starCount; i++) {
      sprite.drawSpot(stars[i].x, stars[i].y, stars[i].size, stars[i].color);
    }
  }

  void updateStars() {
    for (int i = 0; i < starCount; i++) {
      stars[i].x -= stars[i].velocity;
    }
  }

  float scaleYPos(float value) {
    // intentionally not capping to 40
    float cappedValue = value > 400 ? 400 : value;

    return scaleLinear(cappedValue, MIN_CGM_VALUE, 400, graphBottomYPos, graphTopYPos);
  }

  void drawCatepillar(bool blink = false) {
    int leftPadding = 36;

    uint16_t previousColor = TFT_BLACK;
    float x;
    float y = -50; // render eyes off screen in case of no data.
    float v;
    float prevV;
    int ageInSeconds = calculateLastCGMTimeDifferenceInSeconds();
    int dotSpacing = 7;

    for (int i = 0; i < 23; i++) {
      float ageOffset = (ageInSeconds / 60.0 / 5.0) * dotSpacing;
      x = leftPadding + (i * dotSpacing) - ageOffset;
      prevV = v;
      v = bgValues[i];

      if (v > 1) {
        if (i > 0 && prevV > 1) {
          // interpolate between the two values
          float v2 = (v + prevV) / 2;
          float y2 = scaleYPos(v2);
          uint16_t color = getGradientColorAsInt(v2);
          sprite.drawSpot(x - (dotSpacing / 2), y2, dotRadius, color, 0x00FFFFFF);
        }

        y = scaleYPos(v);
        uint16_t color = getGradientColorAsInt(v);
        sprite.drawSpot(x, y, dotRadius, color, 0x00FFFFFF);
        previousColor = color;
      }
    }

    if (blink == true) {
      // eyes closed
      sprite.drawSpot(x + 15, y - 2, eyeRadius, previousColor, previousColor);
      sprite.drawSpot(x - 11, y - 2, eyeRadius, previousColor, previousColor);
    } else {
      // eyes open
      sprite.drawSpot(x + 15, y - 2, eyeRadius, TFT_WHITE, previousColor);
      sprite.drawSpot(x - 11, y - 2, eyeRadius, TFT_WHITE, previousColor);

      int rightPupilX = x + 15;
      int rightPupilY = y - 2;
      int leftPupilX = x - 11;
      int leftPupilY = y - 2;

      int movementDistance = 2;
      // pupil position based on trend
      if (trendNumber == 1 || trendNumber == 2) {
        // up:
        rightPupilY -= movementDistance;
        leftPupilY -= movementDistance;
      } else if (trendNumber == 3) {
        // up right:
        rightPupilX += movementDistance;
        leftPupilX += movementDistance;
        rightPupilY -= movementDistance;
        leftPupilY -= movementDistance;
      } else if (trendNumber == 4) {
        // right:
        rightPupilX += movementDistance;
        leftPupilX += movementDistance;
      } else if (trendNumber == 5) {
        // down right:
        rightPupilX += movementDistance;
        leftPupilX += movementDistance;
        rightPupilY += movementDistance;
        leftPupilY += movementDistance;
      } else if (trendNumber == 6 || trendNumber == 7) {
        // down:
        rightPupilY += movementDistance;
        leftPupilY += movementDistance;
      }
      sprite.drawSpot(rightPupilX, rightPupilY, pupilRadius, TFT_BLACK);
      sprite.drawSpot(leftPupilX, leftPupilY, pupilRadius, TFT_BLACK);
    }
  }

  void render(bool blink) {
    isRendering = true;
    safePrintln("FaceCaterpillar::render() started...");

    if (!didInitStars) {
      initStars();
      didInitStars = true;
    }

    sprite.fillSprite(TFT_BLACK);

    drawStars();

    drawCatepillar(blink);


    char timeStr[TIME_STR_SIZE];
    getLocalTimeStr(timeStr, sizeof(timeStr), timezoneOffset);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(TL_DATUM);
    int timeStrLength = sprite.drawString(timeStr, 24, 20);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(lightGray);
    sprite.setTextDatum(TL_DATUM);
    sprite.drawString(getTodaysWeekdayAndDate(), 24 + timeStrLength + 12, 20);

    // sprite.loadFont(LILITA_H1_FONT);
    // sprite.setTextColor(timeShadow);
    // sprite.setTextDatum(ML_DATUM);
    // sprite.drawString(timeStr, 26, 65);

    // sprite.loadFont(LILITA_H1_FONT);
    // sprite.setTextColor(TFT_WHITE);
    // sprite.setTextDatum(ML_DATUM);
    // sprite.drawString(timeStr, 26, 60);

    String lastReadingTime = formatLastReadingTime(lastCGMTime);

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
    isRendering = false;
    safePrintln("FaceCaterpillar::render() finished.");
  }

  void setNextBlinkTime() {
    nextBlinkTime = millis() + random(1000, 6000);
  }

  void reRender() {
    if (isRendering == true) {
      return;
    }

    if (nextBlinkTime == 0) {
      setNextBlinkTime();
    }

    // bool shouldRender = false;

    // // updateStars once per second:
    // int second = getCurrentSeconds();
    // if (lastSecond != second) {
    //   safePrintln("Updating star positions...");
    //   updateStars();
    //   lastSecond = second;
    //   shouldRender = true;
    // }

    bool shouldRender = false;

    bool charging = isCharging();

    if (charging && !batteryIconIsCharging) {
      batteryIconIsCharging = true;
      shouldRender = true;
    } else if (!charging && batteryIconIsCharging) {
      batteryIconIsCharging = false;
      shouldRender = true;
    }

    if (isBlinking) {
      isBlinking = false;
      shouldRender = true;
    } else {
      if (millis() > nextBlinkTime) {
        setNextBlinkTime();
        isBlinking = true;
        safePrintln("Blinking caterpillar...");
        shouldRender = true;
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

    if (shouldRender == true) {
      render(isBlinking);
    }
  }
}
