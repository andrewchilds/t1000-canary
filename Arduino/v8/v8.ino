#include <NimBLEDevice.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_task_wdt.h>
#include "esp_pm.h"
// #include "esp_wifi.h"
#include "esp_sleep.h"

#include "Accelerometer.h"
#include "BatteryUtils.h"
#include "BLEManager.h"
#include "Dates.h"
#include "Display.h"
#include "Haptics.h"
#include "Globals.h"
#include "PrintUtils.h"
#include "SleepUtils.h"

// Task handles
TaskHandle_t inputTaskHandle = NULL;
TaskHandle_t bleTaskHandle = NULL;
TaskHandle_t reRenderTaskHandle = NULL;

// Display state and timer
bool hasLetGoOfButtonAtLeastOnce = false;
bool hasCycledFace = false;

void inputTask(void *parameter);
void bleTask(void *parameter);
void reRenderTask(void *parameter);

unsigned long lastButtonChangeTime = 0;

void handleWakeup() {
  const uint64_t wakeup_pin_mask = (1ULL << BUTTON_PIN) | (1ULL << ACCEL_INT1_PIN) | (1ULL << ACCEL_INT2_PIN);

  esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
  uint64_t wakeup_pin_status = esp_sleep_get_ext1_wakeup_status();

  if (wakeup_pin_status & (1ULL << BUTTON_PIN)) {
    wasWokenUpByButton = true;
    safePrintln("Woke up from deep sleep due to button push (GPIO 21).");
  } else if (wakeup_pin_status & (1ULL << ACCEL_INT1_PIN)) {
    wasWokenUpByAccelerometer = true;
    safePrintln("Woke up from deep sleep due to accelerometer interrupt 1.");
  } else if (wakeup_pin_status & (1ULL << ACCEL_INT2_PIN)) {
    wasWokenUpByAccelerometer = true;
    wasWokenUpByMovement = true;
    safePrintln("Woke up from deep sleep due to accelerometer interrupt 2.");
  }

  esp_sleep_enable_ext1_wakeup(wakeup_pin_mask, ESP_EXT1_WAKEUP_ANY_HIGH);
}

void inputTask(void *parameter) {
  while (true) {
    // safePrintln("inputTask running. State = " + getCurrentStateName());

    // Check for tap or button input
    bool isTapped = Accelerometer::isTapped();

    if (wasWokenUpByAccelerometer == true && hasLetGoOfButtonAtLeastOnce == false) {
      hasLetGoOfButtonAtLeastOnce = true;
    }

    unsigned long currentMillis = millis(); // Capture the current time

    if (digitalRead(BUTTON_PIN) == HIGH && buttonIsPressed == false) {
      if (currentMillis - lastButtonChangeTime > 20) { // Debounce delay
        safePrintln("Button is pressed...");
        buttonIsPressed = true;
        buttonPressStartTime = millis();
        lastButtonChangeTime = currentMillis;
      }
    } else if (digitalRead(BUTTON_PIN) == LOW && buttonIsPressed == true) {
      if (currentMillis - lastButtonChangeTime > 20) { // Debounce delay
        buttonIsPressed = false;
        hasLetGoOfButtonAtLeastOnce = true;
        lastButtonChangeTime = currentMillis;
        hasCycledFace = false;
        safePrintln("Button was pressed for " + String(millis() - buttonPressStartTime) + "ms");

        if (resetCountdownIsActive) {
          resetCountdownIsActive = false;
          resetCountdownTimeInSeconds = 0;
          if (displayIsOn) {
            pauseLightSleepCycle = true;
            Display::renderCurrentFace();
            delay(50);
            pauseLightSleepCycle = false;
          }
        }

        if (millis() > 1000 && (millis() - buttonPressStartTime) < 400) {
          if (displayIsOn) {
            Display::fadeOut(500);
          }

          if (currentFace == FACE_PAIRING) {
            goToBigSleep();
          } else {
            if (bluetoothIsActive != true) {
              safePrintln("Bluetooth is not active, going back to sleep.");
              goToSleep();
            } else {
              safePrintln("Bluetooth is active, waiting for BLE connection to finish...");
            }
          }
        }
      }
    }

    // We don't want the pairing scren to be interactive beyond a quick button press to go back to sleep.
    if (buttonIsPressed && currentFace != FACE_PAIRING) {
      unsigned long buttonPressDuration = millis() - buttonPressStartTime;
      safePrintln("Button pressed for " + String(buttonPressDuration) + "ms");

      if (buttonPressDuration >= 8000) {
        safePrintln("Button held for " + String(buttonPressDuration) + "ms. Restarting...");
        Display::fadeOut(500);
        Display::renderBlankScreen();
        BLE::clearBondingInfo();
        resetGlobalState();
        esp_restart();
      } else if (buttonPressDuration >= 7000) {
        resetCountdownTimeInSeconds = 1;
      } else if (buttonPressDuration >= 6000) {
        resetCountdownTimeInSeconds = 2;
      } else if (buttonPressDuration >= 5000) {
        resetCountdownTimeInSeconds = 3;
      } else if (buttonPressDuration >= 4000) {
        resetCountdownTimeInSeconds = 4;
      } else if (buttonPressDuration >= 3000) {
        resetCountdownTimeInSeconds = 5;
        resetCountdownIsActive = true;
      } else if (buttonPressDuration >= 400 && hasLetGoOfButtonAtLeastOnce == true && hasCycledFace == false) {
        safePrintln("Button held for " + String(buttonPressDuration) + "ms");
        // cycle through faces on button press
        displayTurnOffTime = millis() + 9000;
        Display::renderNextFace();
        hasCycledFace = true;
      }
    }

    if (wasWokenUpByButton || wasWokenUpByAccelerometer || isTapped) {
      wasWokenUpByButton = false;
      wasWokenUpByAccelerometer = false;

      if (!displayIsOn && !wasWokenUpByMovement) {
        safePrintln("Display is off, turning on...");
        Display::init();
        if (!BLE::hasBondedDevices()) {
          currentFace = FACE_PAIRING;
          displayTurnOffTime = millis() + (60 * 1000);
        } else {
          displayTurnOffTime = millis() + (9 * 1000);
        }
        Display::renderCurrentFace();
        Display::fadeIn(500);
      } else {
        if (isTapped) {
          Display::fadeOut(500);
          goToSleep();
        }
      }
    }

    // Handle case where the button is pressed while the device is already doing a BLE poll with the display off
    if (!displayIsOn && !isFading && bluetoothIsActive && buttonIsPressed && currentState != IS_BOOTING && currentFace != FACE_PAIRING) {
      safePrintln("Button pressed while BLE is active and display is off, turning on...");
      Display::init();
      displayTurnOffTime = millis() + (9 * 1000);
      Display::renderCurrentFace();
      Display::fadeIn(500);
    }

    // Turn off the display and go to sleep if it has been on for more than 10 seconds
    if (displayIsOn && (millis() > displayTurnOffTime) && currentFace != FACE_PAIRING) {
      safePrintln("Display has been on for 10 seconds, turning off and going to sleep...");
      Display::fadeOut();
      if (bluetoothIsActive) {
        safePrintln("Bluetooth is active, waiting for BLE connection to finish...");
      } else {
        safePrintln("Bluetooth is not active, going back to sleep.");
        goToSleep();
      }
    }

    if (currentState == IS_BOOTING) {
      safePrintln("Updating currentState to HAS_BOOTED.");
      currentState = HAS_BOOTED;
    }

    // Small delay to prevent the task from running continuously
    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

void bleTask(void *parameter) {
  while (true) {
    // safePrintln("bleTask running. State = " + getCurrentStateName());

    if (currentState == HAS_BOOTED) {
      if (!BLE::initAndScanIfNeeded()) {
        if (!displayIsOn) {
          safePrintln("BLE connect not needed, display is not on, going back to sleep.");
          goToSleep();
        }
      }

      // delete this task so it only runs once:
      vTaskDelete(NULL);
    }

    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

void reRenderTask(void *parameter) {
  while (true) {
    // safePrintln("reRenderTask running. State = " + getCurrentStateName());
    Accelerometer::addAccelDiff();

    if (displayIsOn == true && ledcInitialized == true && isFading == false) {
      Display::reRenderCurrentFace();
    }

    // Force a 30 second timeout on BLE connection attempts.
    if (displayIsOn == false && tryingToReconnect == true && millis() > 30000) {
      safePrintln("BLE reached a 30 second timeout on attempting to reconnect, going back to sleep.");
      goToSleep();
    }

    vTaskDelay(5 / portTICK_PERIOD_MS);

    if (canGoToLightSleep()) {
      goToLightSleep(95);
    } else {
      vTaskDelay(95 / portTICK_PERIOD_MS);
    }
  }
}

void configurePowerManagement() {
  // Ensure WiFi is disabled:
  // I don't think this has an impact given we're not initializing WiFi.
  // esp_wifi_stop();
  // esp_wifi_deinit();
  // esp_wifi_set_mode(WIFI_MODE_NULL); // Set Wi-Fi mode to NULL to completely disable it

  esp_pm_config_esp32s3_t pm_config = {
    .max_freq_mhz = 80,         // Maximum CPU frequency. 240 is the default, 80 is the minimum value accepted.
    .min_freq_mhz = 20,         // Minimum CPU frequency. 10 is the absolute minimum, 40 may be more balanced.
    .light_sleep_enable = true  // Enable light sleep if no locks are held by FreeRTOS tasks
  };
  esp_pm_configure(&pm_config);
}

void handleDeadBattery() {
  Display::init();
  Display::renderDeadBatteryScreen();
  Display::fadeIn(500);
  goToLightSleep(5000);
  Display::fadeOut(500);

  goToBigSleep();
}

void setup() {
  Serial.begin(115200);

  bootCount++;

  // Ensure different random seed on each boot:
  randomSeed(analogRead(0));

  Wire.begin(I2C_SDA, I2C_SCL);

  pinMode(BUTTON_PIN, INPUT);
  pinMode(CHARGING_PIN, INPUT);

  // if (isPluggedIn()) {
    // while (!Serial) {
    //   delay(10);
    // }
  // }

  analogReadResolution(12); // set for ADC voltage monitoring
  configurePowerManagement();

  handleWakeup();

  Accelerometer::init();
  Accelerometer::disableMovementInterrupt();

  Haptics::init();

  // Haptics::playSugarBeat(100, -10);
  // delay(1000);
  // Haptics::playSugarBeat(120, -25);
  // delay(1000);
  // Haptics::playSugarBeat(200, 25);
  // delay(1000);
  // Haptics::playSugarBeat(300, 20);

  averagedVoltage = getAveragedVoltage();

  int batteryLevel = getBatteryLevel();
  if (batteryLevel == 0) {
    handleDeadBattery();
    return;
  }

  esp_task_wdt_init(60, true); // 60 second timeout, panic or no panic

  safePrintln("Creating tasks...");

  // Create FreeRTOS tasks
  xTaskCreate(inputTask, "Input Task", 4096, NULL, 2, &inputTaskHandle);
  xTaskCreate(bleTask, "BLE Task", 4096, NULL, 1, &bleTaskHandle);
  xTaskCreate(reRenderTask, "Render Task", 4096, NULL, 1, &reRenderTaskHandle);

  safePrintln("setup finished.");
}

void loop() {
  // Everything is handled by FreeRTOS tasks, so loop() can be empty.
}
