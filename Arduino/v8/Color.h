#ifndef COLOR_H
#define COLOR_H

#include <Arduino.h>

// Color definitions
uint16_t rgbColor(uint8_t r, uint8_t g, uint8_t b);

extern const uint16_t brightRed;
extern const uint16_t brightYellow;

extern const uint16_t softRed;
extern const uint16_t softOrange;
extern const uint16_t softYellow;
extern const uint16_t softGreen;
extern const uint16_t softBlue;
extern const uint16_t softPurple;

extern const uint16_t darkBlue;

extern const uint16_t veryLightGray;
extern const uint16_t lightGray;
extern const uint16_t mediumGray;
extern const uint16_t darkGray;

struct RGB {
  int red;
  int green;
  int blue;
};

struct ColorPoint {
  float bgValue;
  RGB color;
};

RGB getGradientColor(float currentBg);

uint16_t getGradientColorAsInt(float currentBg);

uint16_t blendColor(uint16_t fg, uint16_t bg, uint8_t alpha);

#endif // COLOR_H
