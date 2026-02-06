#include <Arduino.h>
#include "esp32-hal-ledc.h" // ledc functions
#include "driver/rtc_io.h" // rtc_gpio functions
#include <TFT_eSPI.h>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h> // Semaphore functions

#include "BatteryUtils.h"
#include "Color.h"
#include "Display.h"
#include "Globals.h"
#include "Fonts.h"
#include "PrintUtils.h"
#include "Utils.h"

#include "FaceCaterpillar.h"
#include "FaceLCD.h"
#include "FacePairing.h"
#include "FaceColorTime.h"
#include "FaceDigital.h"

/*
// Function to draw an anti-aliased circle with alpha blending
void drawAntiAliasedCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color, uint8_t alpha) {
  for (int16_t y = -r; y <= r; y++) {
    for (int16_t x = -r; x <= r; x++) {
      int16_t distance = sqrt(x * x + y * y);
      if (distance < r) {
        uint16_t bgColor = tft.readPixel(x0 + x, y0 + y); // Read the background color
        uint16_t blendedColor = blendColor(color, bgColor, alpha);
        tft.drawPixel(x0 + x, y0 + y, blendedColor);
      }
    }
  }
}
*/

// Function to get the local time as a human-readable string in 12-hour "H:MM" format,
// adjusted by a given timezone offset in seconds. The result is placed in the provided buffer.
void getLocalTimeStr(char *buffer, unsigned int bufferSize, int timezoneOffsetInSeconds) {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        // Adjust the timeinfo structure by the timezoneOffset
        time_t rawtime = mktime(&timeinfo);
        rawtime += timezoneOffsetInSeconds;
        localtime_r(&rawtime, &timeinfo); // Update timeinfo with the adjusted time

        int hour = timeinfo.tm_hour % 12;
        hour = hour ? hour : 12; // Convert "0" hour to "12" for 12-hour format readability

        // Use %d for the hour to avoid zero-padding, and %02d for minutes to ensure zero-padding
        snprintf(buffer, bufferSize, "%d:%02d", hour, timeinfo.tm_min);
    } else {
        // Ensuring a default value if time couldn't be obtained. Prevent undefined content.
        strncpy(buffer, "??:??", bufferSize - 1);
        buffer[bufferSize - 1] = '\0'; // Ensuring null-termination
    }
}

String formatLastReadingTime(char* lastReadingTimestamp) {
    long long lastReadingMillis = atoll(lastReadingTimestamp);
    time_t lastReadingTime = lastReadingMillis / 1000; // Convert to seconds
    time_t now;
    time(&now);

    double diffInSeconds = difftime(now, lastReadingTime);
    int diffInMinutes = diffInSeconds / 60;

    if (diffInMinutes < 1) {
        return "Now";
    } else if (diffInMinutes == 1) {
      return "1m ago";
    } else if (diffInMinutes < 30) {
        char buffer[12]; // Make sure this buffer is large enough for your string
        sprintf(buffer, "%lum ago", diffInMinutes);
        String s = String(buffer);
        safePrintln(s);
        return s;
    } else {
        return "No data";
    }
}

String formatRoundedDifference(float a, float b) {
  // Calculate the difference
  float diffFloat = a - b;

  // Manually round the difference to the nearest integer
  // Add 0.5 if positive, subtract 0.5 if negative, then cast to int
  int diff = diffFloat > 0 ? static_cast<int>(diffFloat + 0.5) : static_cast<int>(diffFloat - 0.5);

  // Handle the case where the difference is 0
  if (diff == 0) {
    return "";
  }

  return String(diff > 0 ? "+" : "") + bgUnit(diff);
}

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite sprite = TFT_eSprite(&tft);
TFT_eSprite spinnerSprite = TFT_eSprite(&tft);

SemaphoreHandle_t spiMutex;

void drawAlertIcon(int x, int y) {
  sprite.drawWideLine(x, y, x + 20, y + 30, 2, softYellow);
  sprite.drawWideLine(x + 20, y + 30, x - 20, y + 30, 2, softYellow);
  sprite.drawWideLine(x, y, x - 20, y + 30, 2, softYellow);

  sprite.fillTriangle(x, y + 1, x + 19, y + 30, x - 19, y + 30, softYellow);

  sprite.loadFont(INTER_H3_FONT);
  sprite.setTextDatum(MC_DATUM);
  sprite.setTextColor(TFT_BLACK);

  sprite.drawString("!", x, y + 20);
}

namespace Display {

  bool semaphoreInitialized = false;

  void initSemaphore() {
    if (!semaphoreInitialized) {
      spiMutex = xSemaphoreCreateMutex();
      semaphoreInitialized = true;
    }
  }

  bool takeSemaphore() {
    initSemaphore();
    return xSemaphoreTake(spiMutex, portMAX_DELAY) != pdTRUE;
  }

  bool giveSemaphore() {
    return xSemaphoreGive(spiMutex) != pdTRUE;
  }

  void init() {
    rtc_gpio_deinit(GPIO_NUM_9); // Reset GPIO state, if previously used for other purposes
    rtc_gpio_hold_dis(GPIO_NUM_9);

    // These are the function calls using esp32 2.x (stable):
    ledcSetup(LEDC_CHANNEL, LEDC_BASE_FREQ, LEDC_RESOLUTION);
    ledcAttachPin(LED_PIN, LEDC_CHANNEL);

    if (ledcSetup(LEDC_CHANNEL, LEDC_BASE_FREQ, LEDC_RESOLUTION) == 0) {
      // TODO: alert user, or possibly restart the device.
      safePrintln("Error setting up LEDC");
      return;
    }

    // If we were using esp32 3.x, this is what we would use instead:
    // ledcAttach(LED_PIN, LEDC_BASE_FREQ, LEDC_RESOLUTION);

    initSemaphore();

    tft.init();
    tft.setRotation(0); // 0 = portrait, 1 = landscape, 2 = inverted-portrait, 3 = inverted-landscape

    tft.initDMA();

    sprite.setColorDepth(16);
    sprite.createSprite(TFT_WIDTH, TFT_HEIGHT);

    spinnerSprite.setColorDepth(16);
    spinnerSprite.createSprite(20, 20);

    ledcInitialized = true;
    displayIsOn = true;

    backlightOff();
  }

  void fadeIn(int microSeconds) {
    if (ledcInitialized == false) {
      return;
    }

    isFading = true;
    safePrintln("Fading in...");
    uint32_t maxDuty = (1 << LEDC_RESOLUTION) - 1; // Calculate max duty cycle based on resolution
    for (uint32_t dutyCycle = 0; dutyCycle <= maxDuty; dutyCycle += (maxDuty/255)) {
      ledcWrite(LEDC_CHANNEL, dutyCycle);
      delayMicroseconds(microSeconds);
    }
    delay(10);
    backlightOn();
    isFading = false;
  }

  void fadeOut(int microSeconds) {
    if (ledcInitialized == false) {
      return;
    }

    isFading = true;
    safePrintln("Fading out...");
    uint32_t maxDuty = (1 << LEDC_RESOLUTION) - 1; // Calculate max duty cycle based on resolution
    for (uint32_t dutyCycle = maxDuty; dutyCycle > 0; dutyCycle -= (maxDuty/255)) {
      ledcWrite(LEDC_CHANNEL, dutyCycle);
      delayMicroseconds(microSeconds);
    }
    delay(10);
    backlightOff();
    isFading = false;
  }

  void backlightOn() {
    if (ledcInitialized == false) {
      return;
    }

    ledcWrite(LEDC_CHANNEL, 255);
    delay(10);
    displayIsOn = true;
  }

  void backlightOff() {
    if (ledcInitialized == false) {
      return;
    }

    ledcWrite(LEDC_CHANNEL, 0);
    delay(10);
    displayIsOn = false;
  }

  void renderCurrentFace() {
    if (takeSemaphore()) {
      safePrintln("Failed to take SPI mutex in renderCurrentFace");
      return;
    }

    switch (currentFace) {
      case FACE_PAIRING:
        FacePairing::render();
        break;
      case FACE_CATERPILLAR:
        FaceCaterpillar::render();
        break;
      case FACE_LCD:
        FaceLCD::render();
        break;
      case FACE_COLORTIME:
        FaceColorTime::render();
        break;
      case FACE_DEX:
      case FACE_DIGITAL:
        FaceDigital::render();
        break;
    }

    giveSemaphore();
  }

  void reRenderCurrentFace() {
    if (takeSemaphore()) {
      safePrintln("Failed to take SPI mutex in reRenderCurrentFace");
      return;
    }

    if (resetCountdownIsActive == true) {
      renderResetCountdownScreen();
    } else if (phoneAppSeemsClosed == false) {
      switch (currentFace) {
        case FACE_PAIRING:
          FacePairing::reRender();
          break;
        case FACE_CATERPILLAR:
          FaceCaterpillar::reRender();
          break;
        case FACE_LCD:
          FaceLCD::reRender();
          break;
        case FACE_COLORTIME:
          FaceColorTime::reRender();
          break;
        case FACE_DEX:
        case FACE_DIGITAL:
          FaceDigital::reRender();
          break;
      }
    }

    giveSemaphore();
  }

  void renderNextFace() {
    // This can happen e.g. when the caterpillar face starts rendering and doesn't finish before the next face starts rendering.
    if (isRendering == true) {
      delay(10);
      renderNextFace();
      return;
    }

    fadeOut(400);
    currentFace += 1;

    // If we loop around, skip over FACE_PAIRING (0)
    if (currentFace > totalFaces) {
      currentFace = 1;
    }

    safePrintln("Current face updated to: " + String(currentFace));
    renderCurrentFace();
    delay(50);
    fadeIn(400);
  }

  void renderBlankScreen() {
    if (takeSemaphore()) {
      safePrintln("Failed to take SPI mutex in renderBlankScreen");
      return;
    }

    safePrintln("Rendering blank screen...");
    sprite.fillScreen(TFT_BLACK);
    sprite.pushSprite(0, 0);

    safePrintln("giving back SPI mutex");
    giveSemaphore();
    safePrintln("Blank screen rendered.");
  }

  void renderDeadBatteryScreen() {
    if (takeSemaphore()) {
      safePrintln("Failed to take SPI mutex in renderDeadBatteryScreen");
      return;
    }

    sprite.fillScreen(TFT_BLACK);
    drawBatteryIcon(110, 140, TFT_RED, TFT_BLACK);
    sprite.pushSprite(0, 0);

    giveSemaphore();
  }

  void renderAppNotOpenScreen() {
    if (takeSemaphore()) {
      safePrintln("Failed to take SPI mutex in renderAppNotOpenScreen");
      return;
    }

    sprite.fillScreen(TFT_BLACK);

    // draw "alert" triangle icon
    drawAlertIcon(120, 60);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextDatum(MC_DATUM);
    sprite.setTextColor(TFT_WHITE);
    sprite.drawString("App is Closed", 120, 135);

    sprite.setTextColor(lightGray);
    sprite.drawString("Open the app and", 120, 180);
    sprite.drawString("enable Bluetooth.", 120, 210);

    sprite.pushSprite(0, 0);

    giveSemaphore();
  }

  void renderResetCountdownScreen() {
    sprite.fillScreen(TFT_BLACK);

    // sprite.fillRoundRect(20, 50, 200, 180, 16, darkGray);

    sprite.loadFont(INTER_H3_FONT);
    sprite.setTextColor(TFT_WHITE);
    sprite.setTextDatum(MC_DATUM);
    sprite.drawString("Resetting in...", 120, 106);

    sprite.loadFont(INTER_H1_FONT);
    sprite.setTextColor(TFT_YELLOW);
    sprite.setTextDatum(MC_DATUM);
    sprite.drawString(String(resetCountdownTimeInSeconds), 120, 168);

    sprite.pushSprite(0, 0);
  }
}

void drawSpinner(int x, int y, int spinNumber, int16_t fgColor, int16_t bgColor) {
  int w = 20;
  int h = 20;

  float x0 = w / 2;
  float y0 = h / 2;
  float r1 = 5.5;
  float r2 = 7.0;
  float thickness = 1.2;

  spinnerSprite.fillRect(0, 0, w, h, TFT_BLACK);

  for (int i = 0; i < 8; i++) {
    float x1 = x0 + r1 * cos(i * PI / 4);
    float y1 = y0 + r1 * sin(i * PI / 4);
    float x2 = x0 + r2 * cos(i * PI / 4);
    float y2 = y0 + r2 * sin(i * PI / 4);

    if (i == spinNumber) {
      spinnerSprite.drawWedgeLine(x1, y1, x2, y2, thickness, thickness, fgColor, 0x00FFFFFF);
    } else {
      spinnerSprite.drawWedgeLine(x1, y1, x2, y2, thickness, thickness, bgColor, 0x00FFFFFF);
    }
  }

  spinnerSprite.pushSprite(x, y);
}

void hideSpinner(int x, int y) {
  spinnerSprite.fillRect(0, 0, 20, 20, TFT_BLACK);
  spinnerSprite.pushSprite(x, y);
}

void hideBatteryIcon(int x, int y) {
  int w = 27;
  int h = 14;

  sprite.fillRect(x - 1, y - 1, w + 2, h + 2, TFT_BLACK);
}

void drawBatteryIcon(int x, int y, int16_t fgColor, int16_t bgColor) {
  int w = 27;
  int h = 14;
  int padding = 3;
  int barWidth = 4;
  int barHeight = 6;

  int batteryLevel = getBatteryLevel();
  if (batteryLevel == 0) {
    fgColor = TFT_RED;
  }

  // hideBatteryIcon(x, y);

  sprite.drawRoundRect(x, y, w, h, 3, fgColor);
  sprite.fillRect(x + w, y + 5, 2, 4, fgColor);

  if (isCharging()) {
    sprite.drawLine(x + 7, y + 7, x + 13, y + 4, fgColor);
    sprite.drawLine(x + 7, y + 7, x + 13, y + 5, fgColor);
    sprite.drawLine(x + 7, y + 7, x + 13, y + 6, fgColor);
    // sprite.drawLine(x + 7, y + 7, x + 13, y + 7, fgColor);

    sprite.drawLine(x + 13, y + 4, x + 13, y + 9, fgColor);

    sprite.drawLine(x + 16, y + 6, x + 19, y + 6, fgColor);
    sprite.drawLine(x + 14, y + 7, x + 17, y + 7, fgColor);
    sprite.drawLine(x + 14, y + 8, x + 15, y + 8, fgColor);
  } else {
    for (int i = 1; i <= 4; i++) {
      int innerPadding = i - 1;
      int barX = x + 1 + padding + innerPadding + ((i - 1) * barWidth);
      int barY = y + 1 + padding;

      sprite.fillRect(barX, barY, barWidth, barHeight, i <= batteryLevel ? fgColor : bgColor);
    }
  }
}

void drawUpArrow(float x, float y, float r, bool skinny = false) {
  sprite.drawWedgeLine(x, y - 10, x, y + 10, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x, y - 10, x - (skinny ? 5 : 10), skinny ? y - 5 : y, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x, y - 10, x + (skinny ? 5 : 10), skinny ? y - 5 : y, r, r, TFT_WHITE, TFT_WHITE);
}

void drawDoubleUpArrow(float x, float y, float r) {
  drawUpArrow(x - 6, y, r, true);
  drawUpArrow(x + 6, y, r, true);
}

void drawUpRightArrow(float x, float y, float r) {
  sprite.drawWedgeLine(x + 8, y - 8, x - 8, y + 8, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x + 8, y - 8, x - 5, y - 8, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x + 8, y - 8, x + 8, y + 5, r, r, TFT_WHITE, TFT_WHITE);
}

void drawRightArrow(float x, float y, float r) {
  sprite.drawWedgeLine(x + 10, y, x - 10, y, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x + 10, y, x, y - 10, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x + 10, y, x, y + 10, r, r, TFT_WHITE, TFT_WHITE);
}

void drawDownRightArrow(float x, float y, float r) {
  sprite.drawWedgeLine(x + 8, y + 8, x - 8, y - 8, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x + 8, y + 8, x + 8, y - 5, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x + 8, y + 8, x - 5, y + 8, r, r, TFT_WHITE, TFT_WHITE);
}

void drawDownArrow(float x, float y, float r, bool skinny = false) {
  sprite.drawWedgeLine(x, y + 10, x, y - 10, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x, y + 10, x - (skinny ? 5 : 10), skinny ? y + 5: y, r, r, TFT_WHITE, TFT_WHITE);
  sprite.drawWedgeLine(x, y + 10, x + (skinny ? 5 : 10),  skinny ? y + 5: y, r, r, TFT_WHITE, TFT_WHITE);
}

void drawDownDoubleArrow(float x, float y, float r) {
  drawDownArrow(x - 6, y, r, true);
  drawDownArrow(x + 6, y, r, true);
}

void drawArrow(int trendNumber, float x, float y, float r) {
  switch (trendNumber) {
    case 1:
      drawDoubleUpArrow(x, y, r);
      break;
    case 2:
      drawUpArrow(x, y, r);
      break;
    case 3:
      drawUpRightArrow(x, y, r);
      break;
    case 4:
      drawRightArrow(x, y, r);
      break;
    case 5:
      drawDownRightArrow(x, y, r);
      break;
    case 6:
      drawDownArrow(x, y, r);
      break;
    case 7:
      drawDownDoubleArrow(x, y, r);
      break;
    default:
      break;
  }
}

void drawRunningIcon(float x, float y, int16_t fgColor) {
  // adding either TFT_BLACK or 0x00FFFFFF as the drawWedgeLine bgColor doesn't have a good end result
  int32_t headRadius = 2;
  float line = 1.1;
  float thinLine = 0.8;

  // head
  // for some reason, fillCircle doesn't use the fgColor.
  // sprite.fillCircle(x + 11, y + 1, headRadius, fgColor);
  sprite.drawWedgeLine(x + 11, y + 1, x + 11, y + 1, headRadius, headRadius, fgColor);

  // body
  sprite.drawWedgeLine(x + 10, y + 6, x + 8, y + 12, line, line, fgColor);

  // left arm
  sprite.drawWedgeLine(x + 9, y + 6, x + 6, y + 7, line, line, fgColor);
  sprite.drawWedgeLine(x + 6, y + 7, x + 4, y + 9, line, line, fgColor);

  // right arm
  sprite.drawWedgeLine(x + 12, y + 9, x + 13, y + 10, thinLine, thinLine, fgColor);
  sprite.drawWedgeLine(x + 13, y + 10, x + 15, y + 10, thinLine, thinLine, fgColor);

  // left leg
  sprite.drawWedgeLine(x + 6, y + 15.5, x + 5, y + 17, thinLine, thinLine, fgColor);
  sprite.drawWedgeLine(x + 5, y + 17, x + 2, y + 18, thinLine, thinLine, fgColor);

  // right leg
  sprite.drawWedgeLine(x + 8, y + 12, x + 12, y + 15, line, line, fgColor);
  sprite.drawWedgeLine(x + 12, y + 15, x + 12, y + 20, line, line, fgColor);
}
