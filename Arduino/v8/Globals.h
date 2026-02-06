#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>

#define PASSKEY 1234  // Feel free to change this

#define KICKOFF_CHARACTERISTIC_UUID "59106d49-6280-46d6-9f4b-dcb0464e69df"
#define SETTINGS_CHARACTERISTIC_UUID "246e55b0-b515-412c-984c-c3bf2fe76553"
#define VALUES_CHARACTERISTIC_UUID "d2a450b1-daeb-4511-aac4-2c3873781530"
#define WATCH_DATA_CHARACTERISTIC_UUID "744be5f5-8d6b-4179-83ee-ac0c1d8daa28"

#define BOOT_PIN              GPIO_NUM_0
#define VOLTAGE_MONITOR_PIN   GPIO_NUM_1      // ADC pin
#define CHARGING_PIN          GPIO_NUM_7
#define BUTTON_PIN            GPIO_NUM_14     // RTC GPIO pin

#define I2C_SCL   16
#define I2C_SDA   17

#define ACCEL_INT1_PIN 18
#define ACCEL_INT2_PIN 21

#define LED_PIN          9
#define LEDC_CHANNEL     0
#define LEDC_RESOLUTION  8      // 1 to 16 bits
#define LEDC_BASE_FREQ   5000   // Frequency in Hz

#define TIME_STR_SIZE 6 // "HH:MM" + null terminator

#define MIN_CGM_VALUE 40
#define MAX_CGM_VALUE 400

// Application states
#define IS_BOOTING 0
#define HAS_BOOTED 1
#define IS_SCANNING 2
#define IS_CONNECTING 3
#define IS_CONNECTED 4
#define IS_RECONNECTING 5
#define IS_MAYBE_RESTARTING 6

// Watch faces
#define FACE_PAIRING 0
#define FACE_DIGITAL 1
#define FACE_CATERPILLAR 2
#define FACE_LCD 3
#define FACE_COLORTIME 4
#define FACE_DEX 5

extern int totalFaces;
extern int bootCount;
extern char lastCGMTime[15];
extern bool hasCGMData;
extern int timezoneOffset;
extern int trendNumber;
extern float bgValues[23];
extern float latestBg;
extern float velocity;
extern int isMmol;
extern int chartHeight;
extern int chartLowLine;
extern int chartHighLine;
extern bool accelerometerInitialized;

extern bool movementInterruptEnabled;
extern int noAccelCount;

extern int totalStepsForToday;

extern time_t lastUrgentLowAlertTime;
extern time_t lastUrgentLowSoonAlertTime;
extern time_t lastHighBgAlertTime;
extern time_t lastSensorOutOfRangeAlertTime;

extern bool urgentLowIsActive;
extern int urgentLowThreshold;
extern int urgentLowRepeat;
extern int urgentLowEffect;

extern bool urgentLowSoonIsActive;
extern int urgentLowSoonThreshold;
extern int urgentLowSoonRepeat;
extern int urgentLowSoonEffect;

extern bool highBgIsActive;
extern int highBgDuration;
extern int highBgThreshold;
extern int highBgRepeat;
extern int highBgEffect;

extern bool sensorOutOfRangeIsActive;
extern int sensorOutOfRangeDuration;
extern int sensorOutOfRangeRepeat;
extern int sensorOutOfRangeEffect;

extern unsigned long displayTurnOffTime;

extern int currentFace;
extern int currentState;
extern int sleepTimeInMinutes;
extern int initialScanTimeInSeconds;

extern unsigned long buttonPressStartTime;
extern bool buttonIsPressed;
extern bool displayIsOn;
extern bool isRendering;
extern bool isFading;
extern bool wasWokenUpByButton;
extern bool wasWokenUpByAccelerometer;
extern bool wasWokenUpByMovement;

extern bool ledcInitialized;
extern bool bluetoothIsActive;
extern bool tryingToReconnect;

extern bool pauseLightSleepCycle;
extern bool phoneAppSeemsClosed;

extern bool resetCountdownIsActive;
extern int resetCountdownTimeInSeconds;

extern float accelXDiff;
extern float accelYDiff;
extern float accelZDiff;

extern float currentAccelX;
extern float currentAccelY;
extern float currentAccelZ;

extern int averagedVoltage;

extern unsigned long sleepInMillis;

extern bool useSerial;
extern bool problemWithSerial;

void resetGlobalState();
String getCurrentStateName();

#endif // GLOBALS_H
