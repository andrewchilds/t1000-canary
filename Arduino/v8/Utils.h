#ifndef UTILS_H
#define UTILS_H

#include <vector>

float scaleLinear(float d, float inMin, float inMax, float outMin, float outMax);
float scaleLogarithmic(float value, float inMin, float inMax, float outMin, float outMax);

float capped(float value, float min, float max);

String bgUnit(float bgValue);

int calculateSecondsAwayFromNow(time_t timestamp);
int calculateLastCGMTimeDifferenceInSeconds();

std::vector<float> fillInMissingValues(std::vector<float> bgArray);
float calculateVelocity(std::vector<float> bgArray);

// String formatNumberWithCommas(int num);
String formatStepCount(int num);

#endif // UTILS_H
