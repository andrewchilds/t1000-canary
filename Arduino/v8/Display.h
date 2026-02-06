#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <TFT_eSPI.h>

// void drawAntiAliasedCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color, uint8_t alpha);

void getLocalTimeStr(char *buffer, unsigned int bufferSize, int timezoneOffsetInSeconds);
String formatLastReadingTime(char* lastReadingTimestamp);
String formatRoundedDifference(float a, float b);

extern TFT_eSPI tft;
extern TFT_eSprite sprite;

namespace Display {
  // Initialize display and peripherals
  void init();

  // Control backlight fading
  void fadeIn(int delayInMicroseconds = 1000);
  void fadeOut(int delayInMicroseconds = 2000);

  // Control backlight state
  void backlightOn();
  void backlightOff();

  void renderCurrentFace();
  void reRenderCurrentFace();
  void renderNextFace();

  void renderBlankScreen();
  void renderDeadBatteryScreen();
  void renderAppNotOpenScreen();

  void renderResetCountdownScreen();
}

void drawSpinner(int x, int y, int spinCount, int16_t fgColor, int16_t bgColor);
void hideSpinner(int x, int y);

void drawBatteryIcon(int x, int y, int16_t fgColor, int16_t bgColor);

void drawArrow(int trendNumber, float x, float y, float r = 1.6);

void drawRunningIcon(float x, float y, int16_t fgColor);

#endif // DISPLAY_H
