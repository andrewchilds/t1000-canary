#include <Arduino.h>
#include "driver/rtc_io.h" // rtc_gpio functions

#include "Accelerometer.h"
#include "BatteryUtils.h"
#include "Display.h"
#include "Globals.h"
#include "PrintUtils.h"
#include "Utils.h"

int extraSeconds = 30;

void overrideSleepTimeInMinutes() {
  // default is 10 minutes.

  if (isPluggedIn()) {
    sleepTimeInMinutes = 5;
    return;
  }

  int batteryLevel = getBatteryLevel();

  // This is handled separately in the main setup function.
  // if battery value is "0", go into dead battery mode
  // if (batteryLevel == 0) {
  //   sleepTimeInMinutes = 60 * 24 * 7 * 52; // 1 year
  //   return;
  // }

  // if battery value is "1", sleep for 30 minutes
  if (batteryLevel == 1) {
    if (latestBg > 0 && latestBg < 100) {
      sleepTimeInMinutes = 10;
    } else {
      sleepTimeInMinutes = 20;
    }
    return;
  }

  if (latestBg > 0 && latestBg < 90) {
    sleepTimeInMinutes = 5;
    return;
  }

  float forecastBg = latestBg + (velocity * 5);
  if (velocity != -999 && latestBg > 0 && forecastBg > 0 && forecastBg < 100) {
    sleepTimeInMinutes = 5;
    return;
  }

  // if (latestBg > 200) {
  //   sleepTimeInMinutes = 10;
  //   return;
  // }

  // if (batteryLevel > 3) {
  //   sleepTimeInMinutes = 10;
  //   return;
  // }

  // if (phoneAppSeemsClosed == true) {
  //   sleepTimeInMinutes = 30;
  //   return;
  // }

  // default
  sleepTimeInMinutes = 10;
}

int calculateSleepTimeInSeconds() {
  overrideSleepTimeInMinutes();

  // Guard against missing or empty string lastCGMTime:
  if (strlen(lastCGMTime) == 0) {
    safePrintln("lastCGMTime is empty, defaulting to standard sleep time");
    return (sleepTimeInMinutes * 60) + extraSeconds;
  }

  int diffInSeconds = calculateLastCGMTimeDifferenceInSeconds();
  int sleepTimeInSeconds = diffInSeconds % (sleepTimeInMinutes * 60);

  sleepTimeInSeconds = (sleepTimeInMinutes * 60) - sleepTimeInSeconds;

  if (sleepTimeInSeconds < 0) {
    safePrintln("Sleep time is negative, defaulting to 5 minutes. this shouldn't ever happen.");
    return (sleepTimeInMinutes * 60) + extraSeconds;
  }

  // Adding extra seconds to account for the time for the next data sync
  safePrintln("sleepTimeInSeconds = " + String(sleepTimeInSeconds) + " + 30 = " + String(sleepTimeInSeconds + extraSeconds));

  return sleepTimeInSeconds + extraSeconds;
}

void configureUnusedRTCPins() {
  const gpio_num_t unusedRtcPins[] = {
    GPIO_NUM_2,   // Unused
    GPIO_NUM_5,   // Unused
    GPIO_NUM_6,   // Unused
    GPIO_NUM_8,   // Unused
    GPIO_NUM_15   // Unused
  };

  // Configure all unused RTC GPIOs as outputs held low during sleep
  for(gpio_num_t pin : unusedRtcPins) {
    rtc_gpio_deinit(pin); // Reset GPIO state, if previously used for other purposes
    rtc_gpio_init(pin);
    rtc_gpio_set_direction(pin, RTC_GPIO_MODE_OUTPUT_ONLY);
    rtc_gpio_set_level(pin, 0);
    rtc_gpio_hold_en(pin);
  }
}

void ensureBacklightIsOffDuringDeepSleep() {
  rtc_gpio_deinit(GPIO_NUM_9); // Reset GPIO state, if previously used for other purposes
  rtc_gpio_init(GPIO_NUM_9);
  rtc_gpio_set_direction(GPIO_NUM_9, RTC_GPIO_MODE_OUTPUT_ONLY);
  rtc_gpio_set_level(GPIO_NUM_9, 0); // 0 = low, 1 = high
  // rtc_gpio_pulldown_en(GPIO_NUM_9); // apparently not needed if the pin is set to OUTPUT
  rtc_gpio_hold_en(GPIO_NUM_9);
  gpio_deep_sleep_hold_en();
}

bool canGoToLightSleep() {
  return millis() > 500 && pauseLightSleepCycle == false && currentState != IS_BOOTING && buttonIsPressed == false && bluetoothIsActive == false && isFading == false && displayIsOn == true;
}

void goToLightSleep(int milliseconds) {
  esp_sleep_enable_timer_wakeup(milliseconds * 1000); // in microseconds
  esp_light_sleep_start();
}

void goToSleep(int timeOverride) {
  safePrintln("Going to sleep...");
  int sleepTimeInSeconds = timeOverride > 0 ? timeOverride : calculateSleepTimeInSeconds();

  esp_sleep_enable_timer_wakeup(sleepTimeInSeconds * 1000 * 1000); // in microseconds
  safePrintln("Was awake for " + String(millis()) + " milliseconds");
  safePrintln("Sleeping for " + String(sleepTimeInSeconds) + " seconds...");
  safePrintln("Boot count: " + String(bootCount));

  ensureBacklightIsOffDuringDeepSleep();
  configureUnusedRTCPins();

  safePrintln("---------------------");

  if (ledcInitialized) {
    Display::renderBlankScreen();
  }

  // Give the above time to take effect before sleeping
  delay(10);

  esp_deep_sleep_start();
}

// deep sleep without setting a wakeup timer = should sleep indefinitely
void goToBigSleep() {
  if (ledcInitialized) {
    Display::renderBlankScreen();
  }

  ensureBacklightIsOffDuringDeepSleep();

  Accelerometer::enableSleepMode();

  // Clearing previously set wakeup timer:
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);

  // Give the above time to take effect before sleeping
  delay(10);

  esp_deep_sleep_start();
}

// deep sleep with an accelerometer wakeup
void sleepUntilMovement() {
  safePrintln("Going to sleep until movement is detected.");

  // Clearing previously set wakeup timer:
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);

  // Enable the accelerometer interrupt
  Accelerometer::enableMovementInterrupt();

  // Give the above time to take effect before sleeping
  delay(100);

  esp_deep_sleep_start();
}

void enterBootloaderMode() {
  safePrintln("Entering bootloader mode...");

  // Ensure GPIO0 (BOOT_PIN) stays LOW during restart
  rtc_gpio_hold_dis(GPIO_NUM_0); // Release hold before configuring
  rtc_gpio_init(GPIO_NUM_0);
  rtc_gpio_set_direction(GPIO_NUM_0, RTC_GPIO_MODE_INPUT_OUTPUT);
  rtc_gpio_pullup_dis(GPIO_NUM_0); // Disable pull-up resistor
  rtc_gpio_pulldown_en(GPIO_NUM_0); // Enable pull-down resistor
  rtc_gpio_set_level(GPIO_NUM_0, 0); // Set GPIO0 LOW
  rtc_gpio_hold_en(GPIO_NUM_0); // Hold the value
  gpio_deep_sleep_hold_en();

  delay(50); // Ensure the pin state is set before restart
  esp_restart();
}
