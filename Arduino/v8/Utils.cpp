#include <Arduino.h>
#include <vector>

#include "Globals.h"
#include "PrintUtils.h"
#include "Utils.h"

// scaleLinear(5, 0, 10, 0, 300) === 150
float scaleLinear(float d, float inMin, float inMax, float outMin, float outMax) {
  float scaledIn = (d - inMin) / (inMax - inMin);
  float scaledOut = (scaledIn * (outMax - outMin)) + outMin;

  return scaledOut;
}

// Helper function for logarithmic scaling
float scaleLogarithmic(float value, float inMin, float inMax, float outMin, float outMax) {
  float logMin = log(inMin);
  float logMax = log(inMax);
  float scaledLog = (log(value) - logMin) / (logMax - logMin);

  return (scaledLog * (outMax - outMin)) + outMin;
}

float capped(float value, float min, float max) {
  if (value < min) {
    return min;
  } else if (value > max) {
    return max;
  } else {
    return value;
  }
}

String bgUnit(float bgValue) {
  String result;
  if (isMmol == 1) {
    result = String(bgValue / 18, 1);
  } else {
    result = String(bgValue, 0);
  }

  // Remove leading and trailing whitespace characters,
  // since sometimes the result is " 5" instead of "5" (?)
  result.trim();

  return result;
}

int calculateSecondsAwayFromNow(time_t timestamp) {
  time_t now;
  time(&now);

  return abs(difftime(now, timestamp));
}

int calculateLastCGMTimeDifferenceInSeconds() {
  // Guard against missing or empty string lastCGMTime:
  if (strlen(lastCGMTime) == 0) {
    return 9999;
  }

  int diffInSeconds = calculateSecondsAwayFromNow(atoll(lastCGMTime) / 1000);
  safePrintln("Difference in seconds: " + String(diffInSeconds));

  return diffInSeconds;
}

// Iterate over the values and fill in any zero values if either side of it is not zero, by using the average of the two values.
std::vector<float> fillInMissingValues(std::vector<float> bgArray) {
  for (size_t i = 1; i < bgArray.size() - 1; i++) {
    if (bgArray[i] == 0 && bgArray[i - 1] != 0 && bgArray[i + 1] != 0) {
      bgArray[i] = (bgArray[i - 1] + bgArray[i + 1]) / 2;
    }
  }

  return bgArray;
}

/*
// Reference-based version of fillInMissingValues.
// We don't want to use this version because it modifies the original array -
// we only want the filled in values to be used in the velocity calculation, not displayed to the user.
void fillInMissingValues(std::vector<float>& bgArray) {
  for (size_t i = 1; i < bgArray.size() - 1; i++) {
    if (bgArray[i] == 0 && bgArray[i - 1] != 0 && bgArray[i + 1] != 0) {
      bgArray[i] = (bgArray[i - 1] + bgArray[i + 1]) / 2;
    }
  }
}
*/

float calculateVelocity(std::vector<float> bgArray) {
  // If the array size is less than 5, it's not possible to calculate the velocity
  if (bgArray.size() < 5) {
    return -999.0;
  }

  bgArray = fillInMissingValues(bgArray);

  // if any of the last 5 values are zero, we can't calculate the velocity
  for (size_t i = 0; i < 5; i++) {
    if (bgArray[i] == 0) {
      return -999.0;
    }
  }

  // Weigh newer values more heavily
  const float w1 = 0.29;
  const float w2 = 0.27;
  const float w3 = 0.23;
  const float w4 = 0.21;

  float vel1 = bgArray[0] - bgArray[1];
  float vel2 = (bgArray[0] - bgArray[2]) / 2.0;
  float vel3 = (bgArray[0] - bgArray[3]) / 3.0;
  float vel4 = (bgArray[0] - bgArray[4]) / 4.0;

  // Calculate the weighted average velocity
  float v = (vel1 * w1) + (vel2 * w2) + (vel3 * w3) + (vel4 * w4);

  safePrintln("Average Velocity = " + String(v));

  return v;
}

/*
// Returns "1,234" for 1234
String formatNumberWithCommas(int num) {
  String numStr = String(num);
  int len = numStr.length();

  if (len <= 3) {
    return numStr;
  }

  String formattedNum = "";
  int commaCounter = 0;

  for (int i = len - 1; i >= 0; i--) {
    formattedNum = numStr[i] + formattedNum;
    commaCounter++;
    if (commaCounter == 3 && i != 0) {
      formattedNum = ',' + formattedNum;
      commaCounter = 0;
    }
  }

  return formattedNum;
}
*/

// Returns "123" for 123
// Returns "1.4k" for 1400
// Returns "16k" for 16945
String formatStepCount(int num) {
  String formatted;

  if (num < 1000) {
    formatted = String(num);
  } else if (num < 10000) {
    formatted = String(num / 1000) + "." + String((num % 1000) / 100) + "k";
  } else {
    formatted = String(num / 1000) + "k";
  }

  formatted.trim();
  return formatted;
}

/*
float calculateVelocityWithEvenWeights(std::vector<float> bgArray) {
  // If the array size is less than 5, it's not possible to calculate the velocity
  if (bgArray.size() < 5) {
    return -999.0;
  }

  bgArray = fillInMissingValues(bgArray);

  // if any of the last 4 values are zero, we can't calculate the velocity
  for (size_t i = 0; i < 5; i++) {
    if (bgArray[i] == 0) {
      return -999.0;
    }
  }

  float vel1 = bgArray[0] - bgArray[1];
  float vel2 = (bgArray[0] - bgArray[2]) / 2;
  float vel3 = (bgArray[0] - bgArray[3]) / 3;
  float vel4 = (bgArray[0] - bgArray[4]) / 4;

  float v = (vel1 + vel2 + vel3 + vel4) / 4;

  safePrintln("Average Velocity = " + String(v));

  return v;
}
*/
