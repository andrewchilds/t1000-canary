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

namespace FaceLCD {
  int spinNumber = 0;
  int spinnerX = 188;
  int spinnerY = 53;

  bool bleIsRendered = false;
  bool batteryIconIsCharging = false;

  uint16_t darkGreen = rgbColor(0, 25, 0);
  uint16_t midGreen = rgbColor(30, 160, 0);
  uint16_t brightGreen = rgbColor(60, 255, 0);
  uint16_t darkRed = rgbColor(30, 0, 0);
  uint16_t darkYellow = rgbColor(35, 35, 0);

  void drawBgGraph() {
    int rows = 25;
    int cols = 23;
    int h = 4;
    int w = 7;
    int cellPadding = 1;
    int leftPosition = 29;
    int topPosition = 150;
    int cellIncrement = chartHeight == 300 ? 10 : 14; // (300 - 40) / 25 = 10.4, (400 - 40) / 30 = 14.4
    int ageInSeconds = calculateLastCGMTimeDifferenceInSeconds();

    for (int i = 0; i < rows; i++) {
      int y = topPosition + (i * (h + cellPadding));

      int lowerBound = ((rows - i - 1) * cellIncrement) + MIN_CGM_VALUE;
      int upperBound = lowerBound + cellIncrement - 1;

      bool shouldDrawUpperLine = lowerBound <= chartHighLine && upperBound >= chartHighLine;
      bool shouldDrawLowerLine = lowerBound <= chartLowLine && upperBound >= chartLowLine;
      if (shouldDrawUpperLine || shouldDrawLowerLine) {
        uint16_t lineColor = shouldDrawUpperLine ? brightYellow : brightRed;
        int lineWidth = (cols * (w + cellPadding)) - 1;
        sprite.drawFastHLine(leftPosition, y + h, lineWidth, lineColor);
      }

      // safePrintln("i = " + String(i) + ", lowerBound = " + String(lowerBound) + ", upperBound = " + String(upperBound) + ", shouldDrawUpperLine = " + String(shouldDrawUpperLine) + ", shouldDrawLowerLine = " + String(shouldDrawLowerLine));

      for (int j = 0; j < cols; j++) {
        int x = leftPosition + (j * (w + cellPadding));

        int ageOffset = floor(ageInSeconds / 60 / 5);
        int bgIndex = j + ageOffset;

        float bg = bgIndex < cols ? bgValues[bgIndex] : 0;
        if (bg > upperBound && i == 0) {
          bg = upperBound;
        }

        // Multi-color:
        uint16_t color = upperBound >= chartHighLine ? darkYellow : upperBound >= chartLowLine ? darkGreen : darkRed;
        // Green-screen:
        // uint16_t color = darkGreen;

        if (bg > 39 && bg >= lowerBound && bg <= upperBound) {
          // multi-color:
          color = upperBound >= chartHighLine ? brightYellow : upperBound >= chartLowLine ? brightGreen : brightRed;
          // Green-screen:
          // color = brightGreen;
        }

        sprite.fillRect(x, y, w, h, color);
      }
    }
  }

  void render() {
    safePrintln("FaceLCD::render() started...");

    isRendering = true;
    char timeStr[TIME_STR_SIZE];
    getLocalTimeStr(timeStr, sizeof(timeStr), timezoneOffset);

    sprite.fillSprite(TFT_BLACK);

    sprite.unloadFont();
    sprite.setTextSize(1);
    sprite.setTextDatum(TR_DATUM);

    sprite.setTextColor(darkGreen);
    sprite.drawString("88:88", 164, 26, 7);

    sprite.setTextDatum(TR_DATUM);
    sprite.setTextColor(brightGreen);
    sprite.drawString(timeStr, 164, 26, 7);

    sprite.setTextDatum(TL_DATUM);
    sprite.setTextColor(darkGreen);
    sprite.drawString("888.8", 25, 88, 7);

    sprite.setTextDatum(TR_DATUM);
    sprite.setTextColor(brightGreen);

    String bg;

    // For testing:
    // latestBg = 39.0;

    if (latestBg == 0) {
      bg = "---";
    } else if (latestBg < 40) {
      bg = " L0";
    } else if (latestBg >= 400) {
      bg = " H1";
    } else {
      bg = bgUnit(latestBg);
    }

    int xPos = isMmol ? 164 : 121;
    sprite.drawString(bg, xPos, 88, 7);

    drawBgGraph();
    drawBatteryIcon(185, 28, brightGreen, darkGreen);

    // drawArrow(trendNumber, 120, 120, 1.6);

    sprite.pushSprite(0, 0);

    isRendering = false;
    safePrintln("FaceLCD::render() finished.");
  }

  bool colonVisible = true;

  void renderColon(bool visible) {
    if (visible) {
      tft.setTextColor(brightGreen);
    } else {
      tft.setTextColor(darkGreen);
    }
    tft.setTextDatum(TL_DATUM);
    tft.drawString(":", 88, 26, 7);
  }

  void reRender() {
    if (isRendering == false) {
      bool charging = isCharging();
      if (charging && !batteryIconIsCharging) {
        batteryIconIsCharging = true;
        render();
        delay(20);
      } else if (!charging && batteryIconIsCharging) {
        batteryIconIsCharging = false;
        render();
        delay(20);
      }

      if (bluetoothIsActive == true) {
        drawSpinner(spinnerX, spinnerY, spinNumber, brightGreen, darkGreen);
        spinNumber = (spinNumber + 1) % 8;
        bleIsRendered = true;
      } else if (bluetoothIsActive == false && bleIsRendered == true) {
        hideSpinner(spinnerX, spinnerY);
        spinNumber = 0;
        bleIsRendered = false;
      }

      // get current second:
      int second = getCurrentSeconds();
      bool shouldBeVisible = second % 2 < 1;
      // blink ":" in time string, alternating every 1 second

      if (shouldBeVisible && !colonVisible) {
        colonVisible = true;
        safePrintln("Rendering colon...");
        renderColon(colonVisible);
      } else if (!shouldBeVisible && colonVisible) {
        colonVisible = false;
        safePrintln("Hiding colon...");
        renderColon(colonVisible);
      }
    }
  }
}
