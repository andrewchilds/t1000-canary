#include <Arduino.h>

// #include "PrintUtils.h"
#include "Globals.h"

time_t getNow() {
  time_t now;
  time(&now);

  return now;
}

// Parses a date-time string and sets the ESP32's RTC
void setDateTime(const char* dateTime) {
  struct tm tm;
  long long timestamp = atoll(dateTime);
  time_t epochTimeSec = timestamp / 1000;

  // Adjust for timezone offset
  // epochTimeSec += timezoneOffset;

  // Set system time
  timeval tv = { epochTimeSec, 0 };
  settimeofday(&tv, NULL);
}

// get current timestamp in seconds
unsigned long getCurrentTimestamp() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec;
}

int getCurrentSeconds() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec % 60;
}

// return current day of week, month and date, for example:
// "Fri Jun 2"
String getTodaysDateString() {
  time_t now = time(nullptr);
  now += timezoneOffset; // Apply the timezone offset

  struct tm timeinfo;
  if (!gmtime_r(&now, &timeinfo)) {
    return "???";
  }

  char dateStr[50];
  strftime(dateStr, sizeof(dateStr), "%a %b", &timeinfo);
  String result = String(dateStr) + " " + String(timeinfo.tm_mday); // Append the day without leading zero

  return result;
}

// return "Fri 13" for example, for Friday June 13th.
String getTodaysWeekdayAndDate() {
  time_t now = time(nullptr);
  now += timezoneOffset; // Apply the timezone offset

  struct tm timeinfo;
  if (!gmtime_r(&now, &timeinfo)) {
    return "??";
  }

  char dateStr[20];
  strftime(dateStr, sizeof(dateStr), "%a", &timeinfo);
  String result = String(dateStr) + " " + String(timeinfo.tm_mday); // Append the day without leading zero

  return result;
}
