#include <Arduino.h>
#include "Globals.h"

bool useSerial = true;
bool problemWithSerial = false;

RTC_DATA_ATTR int bootCount = 0;

RTC_DATA_ATTR char lastCGMTime[15] = "";
RTC_DATA_ATTR bool hasCGMData = false;
RTC_DATA_ATTR int timezoneOffset = 0;
RTC_DATA_ATTR int trendNumber = 4;
RTC_DATA_ATTR float bgValues[23];
RTC_DATA_ATTR float latestBg = 0.0;
RTC_DATA_ATTR float velocity = -999.0;
RTC_DATA_ATTR int stepCountsForToday = 0;
RTC_DATA_ATTR int currentFace = FACE_DIGITAL;
RTC_DATA_ATTR int isMmol = 0;
RTC_DATA_ATTR int chartHeight = 300;
RTC_DATA_ATTR int chartLowLine = 70;
RTC_DATA_ATTR int chartHighLine = 250;
RTC_DATA_ATTR bool accelerometerInitialized = false;

RTC_DATA_ATTR int totalStepsForToday = 0;

RTC_DATA_ATTR time_t lastUrgentLowAlertTime = 0;
RTC_DATA_ATTR time_t lastUrgentLowSoonAlertTime = 0;
RTC_DATA_ATTR time_t lastHighBgAlertTime = 0;
RTC_DATA_ATTR time_t lastSensorOutOfRangeAlertTime = 0;

RTC_DATA_ATTR bool urgentLowIsActive = true;
RTC_DATA_ATTR int urgentLowThreshold = 55;
RTC_DATA_ATTR int urgentLowRepeat = 30;
RTC_DATA_ATTR int urgentLowEffect = 15;

RTC_DATA_ATTR bool urgentLowSoonIsActive = true;
RTC_DATA_ATTR int urgentLowSoonThreshold = 70;
RTC_DATA_ATTR int urgentLowSoonRepeat = 30;
RTC_DATA_ATTR int urgentLowSoonEffect = 70;

RTC_DATA_ATTR bool highBgIsActive = true;
RTC_DATA_ATTR int highBgThreshold = 250;
RTC_DATA_ATTR int highBgDuration = 12;
RTC_DATA_ATTR int highBgRepeat = 60;
RTC_DATA_ATTR int highBgEffect = 82;

RTC_DATA_ATTR bool sensorOutOfRangeIsActive = true;
RTC_DATA_ATTR int sensorOutOfRangeDuration = 18;
RTC_DATA_ATTR int sensorOutOfRangeRepeat = 60;
RTC_DATA_ATTR int sensorOutOfRangeEffect = 1;

RTC_DATA_ATTR bool movementInterruptEnabled = false;
RTC_DATA_ATTR int noAccelCount = 0;

unsigned long displayTurnOffTime = 0;

int totalFaces = 4;

int currentState = IS_BOOTING;
int sleepTimeInMinutes = 15;
int initialScanTimeInSeconds = 5;

unsigned long buttonPressStartTime = 0;
bool buttonIsPressed = false;
bool displayIsOn = false;
bool isRendering = false;
bool isFading = false;
bool wasWokenUpByButton = false;
bool wasWokenUpByAccelerometer = false;
bool wasWokenUpByMovement = false;

bool ledcInitialized = false;
bool bluetoothIsActive = false;
bool tryingToReconnect = false;

bool pauseLightSleepCycle = false;

bool resetCountdownIsActive = false;
int resetCountdownTimeInSeconds = 0;

float accelXDiff = 0.0;
float accelYDiff = 0.0;
float accelZDiff = 0.0;

float currentAccelX = 0.0;
float currentAccelY = 0.0;
float currentAccelZ = 0.0;

int averagedVoltage = 0;

unsigned long sleepInMillis = 0;

bool phoneAppSeemsClosed = false;

void resetGlobalState() {
  bootCount = 0;
  lastCGMTime[0] = '\0';
  hasCGMData = false;
  timezoneOffset = 0;
  trendNumber = 4;
  latestBg = 0.0;
  velocity = -999.0;
  stepCountsForToday = 0;
  currentFace = FACE_PAIRING;

  lastUrgentLowAlertTime = 0;
  lastUrgentLowSoonAlertTime = 0;
  lastHighBgAlertTime = 0;
  lastSensorOutOfRangeAlertTime = 0;

  for (int i = 0; i < 23; i++) {
    bgValues[i] = 0.0;
  }
}

String getCurrentStateName() {
  switch (currentState) {
    case IS_BOOTING:
      return "IS_BOOTING";
      break;
    case HAS_BOOTED:
      return "HAS_BOOTED";
      break;
    case IS_SCANNING:
      return "IS_SCANNING";
      break;
    case IS_CONNECTING:
      return "IS_CONNECTING";
      break;
    case IS_CONNECTED:
      return "IS_CONNECTED";
      break;
    case IS_RECONNECTING:
      return "IS_RECONNECTING";
      break;
    case IS_MAYBE_RESTARTING:
      return "IS_MAYBE_RESTARTING";
      break;
    default:
      return "UNKNOWN";
      break;
  }
}