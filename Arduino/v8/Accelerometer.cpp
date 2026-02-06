#include <Arduino.h>
#include "SparkFun_BMA400_Arduino_Library.h"

#include "Accelerometer.h"
#include "Globals.h"
#include "PrintUtils.h"
#include "SleepUtils.h"

#define STEP_CNT0_REG 0x15
#define STEP_CNT1_REG 0x16
#define STEP_CNT2_REG 0x17

int tapInterruptTriggered = 0;
int stepInterruptTriggered = 0;

namespace Accelerometer {

  uint8_t i2cAddress = BMA400_I2C_ADDRESS_DEFAULT; // 0x14

  BMA400 accelerometer;

  void printBMA400Config() {
    uint8_t mode, range, odr, osr, osrLP, dataSource, filter1BW;

    if (accelerometer.getMode(&mode) == BMA400_OK) {
      safePrint("Mode: ");
      safePrintln(mode);
    } else {
      safePrintln("Failed to get mode");
    }

    if (accelerometer.getRange(&range) == BMA400_OK) {
      safePrint("Range: ");
      safePrintln(range);
    } else {
      safePrintln("Failed to get range");
    }

    if (accelerometer.getODR(&odr) == BMA400_OK) {
      safePrint("Output Data Rate (ODR): ");
      safePrintln(odr);
    } else {
      safePrintln("Failed to get ODR");
    }

    if (accelerometer.getOSR(&osr) == BMA400_OK) {
      safePrint("Oversampling Rate (OSR): ");
      safePrintln(osr);
    } else {
      safePrintln("Failed to get OSR");
    }

    if (accelerometer.getOSRLP(&osrLP) == BMA400_OK) {
      safePrint("Low-Power Oversampling Rate (OSRLP): ");
      safePrintln(osrLP);
    } else {
      safePrintln("Failed to get OSRLP");
    }

    if (accelerometer.getDataSource(&dataSource) == BMA400_OK) {
      safePrint("Data Source: ");
      safePrintln(dataSource);
    } else {
      safePrintln("Failed to get Data Source");
    }

    if (accelerometer.getFilter1Bandwidth(&filter1BW) == BMA400_OK) {
      safePrint("Filter 1 Bandwidth: ");
      safePrintln(filter1BW);
    } else {
      safePrintln("Failed to get Filter 1 Bandwidth");
    }
  }

  void tapInterruptHandler() {
    tapInterruptTriggered = 1;
  }

  void stepInterruptHandler() {
    stepInterruptTriggered = 1;
  }

  void initStepCounter() {
    // Here we configure the step counter feature of the BMA400. Step detection
    // and counting is handled entirely by the sensor. The parameters used for
    // step detection can be modified, but it's not recommended and is not well
    // documented; see datasheet for more info. The BMA400 stores the step count
    // as a 24-bit integer, which can be read at any time.
    bma400_step_int_conf config =
    {
        .int_chan = BMA400_UNMAP_INT_PIN // Which pin to use for interrupts
    };

    if (accelerometer.setStepCounterInterrupt(&config) == BMA400_OK) {
      safePrintln("Step counter interrupt configured successfully");
    } else {
      safePrintln("Failed to configure step counter interrupt");
    }

    // Here we configure the INT1 pin to push/pull mode, active high
    if (accelerometer.setInterruptPinMode(BMA400_UNMAP_INT_PIN, BMA400_INT_PUSH_PULL_ACTIVE_1) == BMA400_OK) {
      safePrintln("Interrupt pin mode set successfully");
    } else {
      safePrintln("Failed to set interrupt pin mode");
    }

    // Enable step counter interrupt condition. This must be set to enable step
    // counting at all, even if you don't want interrupts to be generated.
    // In that case,  set the interrupt channel above to BMA400_UNMAP_INT_PIN
    if (accelerometer.enableInterrupt(BMA400_STEP_COUNTER_INT_EN, true) == BMA400_OK) {
      safePrintln("Step counter interrupt enabled successfully");
    } else {
      safePrintln("Failed to enable step counter interrupt");
    }

    // This isn't necessary:
    // Attach the interrupt for step counting
    // attachInterrupt(digitalPinToInterrupt(ACCEL_INT2_PIN), stepInterruptHandler, RISING);
  }

  // This might not allow us to get step counts, so disabling for now.
  void setAutoLowPower() {
    // Set the BMA400 to low power mode
    // accelerometer.setMode(BMA400_MODE_LOW_POWER);

    // Enable auto wakeup interrupt condition
    // accelerometer.enableInterrupt(BMA400_AUTO_WAKEUP_EN, true);

    // Here we configure the sensor to automatically enter low power mode after
    // a timer reaches the timeout threshold. With the "time reset" trigger, the
    // timer is reset if the generic 2 interrupt is triggered, allowing us to
    // stay in normal power mode while motion continues
    // bma400_auto_lp_conf autoLPConfig =
    // {
    //     .auto_low_power_trigger = BMA400_AUTO_LP_TIME_RESET_EN, // drdy, gen1, timeout, timeout reset
    //     .auto_lp_timeout_threshold = 400 // 2.5ms resolution (eg. 400 results in 1s)
    // };
    // accelerometer.setAutoLowPower(&autoLPConfig);
  }

  void enableMovementInterrupt() {
    bma400_tap_conf config =
    {
      .axes_sel = BMA400_TAP_Z_AXIS_EN, // Which axes to evaluate for interrupts (X/Y/Z in any combination)
      .sensitivity = BMA400_TAP_SENSITIVITY_0, // Sensitivity threshold, up to 7 (lower is more sensitive)
      .tics_th = BMA400_TICS_TH_6_DATA_SAMPLES, // Max time between top/bottom peaks of a single tap
      .quiet = BMA400_QUIET_60_DATA_SAMPLES, // Minimum time between taps to trigger interrupt
      .quiet_dt = BMA400_QUIET_DT_4_DATA_SAMPLES, // Minimum time between 2 taps to trigger double tap interrupt
      .int_chan = BMA400_INT_CHANNEL_1 // Which pin to use for interrupts
    };
    accelerometer.setTapInterrupt(&config);

    // Here we configure the INT1 pin to push/pull mode, active high
    accelerometer.setInterruptPinMode(BMA400_INT_CHANNEL_1, BMA400_INT_PUSH_PULL_ACTIVE_1);

    // Enable single tap interrupt condition
    accelerometer.enableInterrupt(BMA400_SINGLE_TAP_INT_EN, true);

    // Setup interrupt handler
    attachInterrupt(digitalPinToInterrupt(ACCEL_INT1_PIN), tapInterruptHandler, RISING);

    movementInterruptEnabled = true;
  }

  void disableMovementInterrupt() {
    if (movementInterruptEnabled) {
      accelerometer.enableInterrupt(BMA400_SINGLE_TAP_INT_EN, false);
      detachInterrupt(digitalPinToInterrupt(ACCEL_INT1_PIN));
      movementInterruptEnabled = false;
    }
  }

  void initTapInterruptDetection() {
    // The tap detection requires a 200Hz Output Data Rate (default)
    // accelerometer.setODR(BMA400_ODR_200HZ);

    // Increasing the range from the default of 4g to the max of 16g helps
    // capture the large acceleration spikes caused by tapping
    // accelerometer.setRange(BMA400_RANGE_16G);

    // Here we configure the tap detection feature of the BMA400. It can detect
    // both single and double taps as a form of user input. There are a number
    // of parameters than can be configured to help distinguish taps from other
    // sources of noise.
    bma400_tap_conf config =
    {
      .axes_sel = BMA400_TAP_Z_AXIS_EN, // Which axes to evaluate for interrupts (X/Y/Z in any combination)
      .sensitivity = BMA400_TAP_SENSITIVITY_7, // Sensitivity threshold, up to 7 (lower is more sensitive)
      .tics_th = BMA400_TICS_TH_18_DATA_SAMPLES, // Max time between top/bottom peaks of a single tap
      .quiet = BMA400_QUIET_60_DATA_SAMPLES, // Minimum time between taps to trigger interrupt
      .quiet_dt = BMA400_QUIET_DT_4_DATA_SAMPLES, // Minimum time between 2 taps to trigger double tap interrupt
      .int_chan = BMA400_INT_CHANNEL_1 // Which pin to use for interrupts
    };
    accelerometer.setTapInterrupt(&config);

    // Here we configure the INT1 pin to push/pull mode, active high
    accelerometer.setInterruptPinMode(BMA400_INT_CHANNEL_1, BMA400_INT_PUSH_PULL_ACTIVE_1);

    // Enable single tap interrupt condition
    // accelerometer.enableInterrupt(BMA400_SINGLE_TAP_INT_EN, true);

    // Enable double tap interrupt condition
    accelerometer.enableInterrupt(BMA400_DOUBLE_TAP_INT_EN, true);

    // Setup interrupt handler
    attachInterrupt(digitalPinToInterrupt(ACCEL_INT1_PIN), tapInterruptHandler, RISING);
  }

  void init() {
    // Check if sensor is connected and initialize
    // Address is optional (defaults to 0x14)
    while (accelerometer.beginI2C(i2cAddress, Wire, accelerometerInitialized) != BMA400_OK) {
      // TODO: display error on screen so user knows what's going on.
      safePrintln("Error: BMA400 not connected, check wiring and I2C address.");
      goToSleep(60 * 5);
    }

    if (accelerometerInitialized == false) {
      // Turning down the Object Data Rate (ODR) to 25Hz, or 25 samples per second.
      // We could go to BMA400_ODR_12_5HZ, but that only saves us 1µA (from 15µA to 14µA).
      accelerometer.setODR(BMA400_ODR_25HZ);

      // Disabling this to see if this saves battery power
      // and reduces absent-minded checking of the watch
      // initTapInterruptDetection();

      initStepCounter();
      accelerometerInitialized = true;
    }
  }

  bool isTapped() {
    if (tapInterruptTriggered == 1) {
      tapInterruptTriggered = 0;
      return true;
    }

    return false;
  }

  void addAccelDiff() {
    // Ensure the latest data is read from the sensor
    accelerometer.getSensorData();

    if (currentAccelX == 0.0) {
      currentAccelX = accelerometer.data.accelX;
      currentAccelY = accelerometer.data.accelY;
      currentAccelZ = accelerometer.data.accelZ;
    } else {
      float diffX = currentAccelX - accelerometer.data.accelX;
      float diffY = currentAccelY - accelerometer.data.accelY;
      float diffZ = currentAccelZ - accelerometer.data.accelZ;

      // Add the sum of the differences to the global variable
      accelXDiff += abs(diffX);
      accelYDiff += abs(diffY);
      accelZDiff += abs(diffZ);

      // safePrint("Accel X diff: ");
      // safePrint(diffX);
      // safePrint("\t");
      // safePrint("Accel Y diff: ");
      // safePrint(diffY);
      // safePrint("\t");
      // safePrint("Accel Z diff: ");
      // safePrintln(diffZ);
    }

    currentAccelX = accelerometer.data.accelX;
    currentAccelY = accelerometer.data.accelY;
    currentAccelZ = accelerometer.data.accelZ;
  }

  // Based on trial and error, completely motionless is around 20-25
  // 38 = on standing desk with slight vibration from typing
  // 75 = trying to be completely still while wearing the watch
  int getAccelDiff() {
    // Return the sum of the differences
    float diff = (accelXDiff + accelYDiff + accelZDiff) * 100;

    return (int)diff;
  }

  void printSensorData() {
    // Get measurements from the sensor. This must be called before accessing
    // the acceleration data, otherwise it will never update
    accelerometer.getSensorData();

    // Print acceleration data
    Serial.print("Acceleration in g's");
    Serial.print("\t");
    Serial.print("X: ");
    Serial.print(accelerometer.data.accelX, 3);
    Serial.print("\t");
    Serial.print("Y: ");
    Serial.print(accelerometer.data.accelY, 3);
    Serial.print("\t");
    Serial.print("Z: ");
    Serial.println(accelerometer.data.accelZ, 3);
  }

  void resetStepCounter() {
    // "If you write value of 0xb1 to command register 0x7E, the values of BMA400 step counter registers will be cleared as shown below."
    // Ref: https://community.bosch-sensortec.com/t5/MEMS-sensors-forum/BMA400-reset-step-count/m-p/96466#M17936
    Wire.beginTransmission(i2cAddress);
    Wire.write(0x7E);
    Wire.write(0xB1);
    Wire.endTransmission();
    safePrintln("Step counter reset to 0.");
  }

  uint32_t getStepCounts() {
    // Get total step count and detected activity type (running/walking/still)
    uint32_t stepCount = 0;
    uint8_t activityType = 0;
    uint32_t correctedStepCount = 0;

    if (accelerometer.getStepCount(&stepCount, &activityType) == BMA400_OK) {
      safePrint("Step count: ");
      safePrint(stepCount);
      safePrint("\t");

      safePrint("Detected activity type: ");
      switch (activityType) {
        case BMA400_RUN_ACT:
          safePrintln("Running");
          break;
        case BMA400_WALK_ACT:
          safePrintln("Walking");
          break;
        case BMA400_STILL_ACT:
          safePrintln("Standing still");
          break;
        default:
          safePrintln("Unknown");
          break;
      }
    } else {
      safePrintln("Failed to get step count and activity type");
    }

    return stepCount;
  }

  void enableSleepMode() {
    if (accelerometer.setMode(BMA400_MODE_SLEEP) == BMA400_OK) {
      safePrintln("BMA400 set to sleep mode");
    } else {
      safePrintln("Failed to set BMA400 to sleep mode!");
    }
  }

  /*
  void checkForInterrupt() {
    if (tapInterruptTriggered == 1) {
      tapInterruptTriggered = 0;

      safePrint("Interrupt occurred!");
      safePrint("\t");

      // Get the interrupt status to know which condition triggered
      uint16_t interruptStatus = 0;
      accelerometer.getInterruptStatus(&interruptStatus);

      if (interruptStatus & BMA400_ASSERTED_S_TAP_INT) {
        safePrintln("Single tap!");
      } else if (interruptStatus & BMA400_ASSERTED_D_TAP_INT) {
        safePrintln("Double tap!");
      } else {
        safePrintln("Wrong interrupt condition!");
      }
    }
  }
  */

}