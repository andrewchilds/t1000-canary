#include <Arduino.h>

#include "Color.h"

uint16_t rgbColor(uint8_t r, uint8_t g, uint8_t b) {
  uint16_t red_565 = map(r, 0, 255, 0, 31);
  uint16_t green_565 = map(g, 0, 255, 0, 63);
  uint16_t blue_565 = map(b, 0, 255, 0, 31);

  return (red_565 << 11) | (green_565 << 5) | blue_565;
}

const uint16_t brightRed = rgbColor(255, 20, 10);
const uint16_t brightYellow = rgbColor(255, 250, 0);

const uint16_t softRed = rgbColor(190, 10, 0);
const uint16_t softOrange = rgbColor(210, 60, 10);
const uint16_t softYellow = rgbColor(160, 150, 20);
const uint16_t softGreen = rgbColor(60, 160, 0);
const uint16_t softBlue = rgbColor(20, 200, 250);
const uint16_t softPurple = rgbColor(140, 0, 180);

const uint16_t darkBlue = rgbColor(0, 100, 160);

const uint16_t veryLightGray = rgbColor(210, 210, 210);
const uint16_t lightGray = rgbColor(180, 180, 180);
const uint16_t mediumGray = rgbColor(140, 140, 140);
const uint16_t darkGray = rgbColor(60, 60, 60);

const ColorPoint colorPoints[] = {
  {65, {220, 0, 0}},    // Red
  {75, {250, 230, 0}},  // Yellow
  {95, {50, 250, 0}},   // Yellowish Green
  {110, {0, 255, 0}},   // Green
  {140, {0, 220, 250}}, // Greenish blue
  {180, {0, 0, 250}},   // Blue
  {220, {120, 0, 250}}, // Reddish blue
  {250, {240, 0, 250}}  // Purple
};
const int numColorPoints = sizeof(colorPoints) / sizeof(ColorPoint);

RGB getGradientColor(float currentBg) {
  if (currentBg <= colorPoints[0].bgValue) {
    return colorPoints[0].color;
  }

  int lastColor = numColorPoints - 1;
  for (int i = 0; i < lastColor; i++) {
    if (currentBg >= colorPoints[i].bgValue && currentBg < colorPoints[i + 1].bgValue) {
      float ratio = (float)(currentBg - colorPoints[i].bgValue) / (colorPoints[i + 1].bgValue - colorPoints[i].bgValue);
      RGB color;
      color.red = (int)(colorPoints[i].color.red + ratio * (colorPoints[i + 1].color.red - colorPoints[i].color.red));
      color.green = (int)(colorPoints[i].color.green + ratio * (colorPoints[i + 1].color.green - colorPoints[i].color.green));
      color.blue = (int)(colorPoints[i].color.blue + ratio * (colorPoints[i + 1].color.blue - colorPoints[i].color.blue));
      return color;
    }
  }

  // Return last color if we're past the last color point
  return colorPoints[lastColor].color;
}

uint16_t getGradientColorAsInt(float currentBg) {
  RGB color = getGradientColor(currentBg);
  return rgbColor(color.red, color.green, color.blue);
}

// Function to blend two colors with a given alpha value (0-255)
uint16_t blendColor(uint16_t fg, uint16_t bg, uint8_t alpha) {
    uint8_t fgR = (fg >> 11) & 0x1F;
    uint8_t fgG = (fg >> 5) & 0x3F;
    uint8_t fgB = fg & 0x1F;

    uint8_t bgR = (bg >> 11) & 0x1F;
    uint8_t bgG = (bg >> 5) & 0x3F;
    uint8_t bgB = bg & 0x1F;

    uint8_t outR = ((fgR * alpha) + (bgR * (255 - alpha))) / 255;
    uint8_t outG = ((fgG * alpha) + (bgG * (255 - alpha))) / 255;
    uint8_t outB = ((fgB * alpha) + (bgB * (255 - alpha))) / 255;

    return (outR << 11) | (outG << 5) | outB;
}
