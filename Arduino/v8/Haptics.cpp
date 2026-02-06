#include <Arduino.h>
#include "Adafruit_DRV2605.h"
#include "Haptics.h"
#include "PrintUtils.h"
#include "Globals.h"
#include "SleepUtils.h"

//  1 - Strong Click 100%
//  4 - Sharp Click 100% - barely noticeable
//  7 - Soft Bump 100%
// 10 - Double Click 100% - noticable
// 14 - Strong Buzz (probably like 500ms alert - preferred for urgent low)
// 15 - 750 ms Alert 100% (also ok for urgent low)
// 16 − 1000 ms Alert 100% (also ok for urgent low)
// 47 - 100% buzz (also ok for urgent low)
// 71 − Transition Ramp Down Long Smooth 2 – 100 to 0% (preferred for low soon)
// 72 - 100 to 0% ramp down medium smooth
// 82 - Transition Ramp Up Long Smooth 1 – 0 to 100% (preferred for high)
// 83 − Transition Ramp Up Long Smooth 2 – 0 to 100% (also preferred for high)
// 84 - 0 to 100% ramp up medium smooth
// 88 − Transition Ramp Up Long Sharp 1 – 0 to 100% (also preferred for high)
// 89 − Transition Ramp Up Long Sharp 2 – 0 to 100% (also preferred for high)

namespace Haptics {

  Adafruit_DRV2605 drv;

  bool isInitialized = false;

  void setRegisters(uint8_t ratedVoltage, uint8_t overdriveClamp) {
    drv.writeRegister8(DRV2605_REG_RATEDV, ratedVoltage);
    drv.writeRegister8(DRV2605_REG_CLAMPV, overdriveClamp);
  }

  void setToStandbyMode() {
    delay(100);
    drv.setMode(0x40);
  }

  void setToActiveMode() {
    // Internal trigger mode
    drv.setMode(DRV2605_MODE_INTTRIG);
  }

  void init() {
    safePrintln("Initializing DRV2605...");

    if (!drv.begin()) {
      // TODO: display error on screen so user knows what's going on.
      safePrintln("Could not find DRV2605");
      delay(1000);
      goToSleep(60 * 5);
    }

    drv.selectLibrary(1); // 1 = ERM, 2 = LRA

    uint8_t ratedVoltage = 141; // 3V
    uint8_t overdriveClamp = 173; // 3.7V
    setRegisters(ratedVoltage, overdriveClamp);

    // I2C trigger by sending 'go' command
    // default, internal trigger when sending GO command
    // drv.setMode(DRV2605_MODE_INTTRIG);

    setToStandbyMode();
  }

  void playEffect(uint8_t effect) {
    if (isInitialized == false) {
      init();
      isInitialized = true;
    }

    setToActiveMode();

    // Give the driver time to go into active mode.
    // This might not be necessary.
    delay(100);

    drv.setWaveform(0, effect);  // play effect
    drv.setWaveform(1, 0);       // end waveform
    drv.go();
  }

  void playQuickeningBeat() {
    playEffect(1);
    delay(260);
    playEffect(1);
    delay(130); // 260 / 2 = 130
    playEffect(1);
    delay(65); // 130 / 2 = 65
    playEffect(1);
    delay(32); // 65 / 2 = 32
    playEffect(1);
    delay(16); // 32 / 2 = 16
    playEffect(1);
  }

  void playSlowingBeat() {
    playEffect(1);
    delay(400);
    playEffect(1);
    delay(560); // 400 * 1.4 = 560
    playEffect(1);
    delay(784); // 560 * 1.4 = 784
    playEffect(1);
  }

  // play a beat based on latest BG value and velocity
  void playSugarBeat(float bg, float vel) {
    int numBeats = bg > 160 ? 4 : 7;

    if (vel == -999) {
      safePrintln("Velocity is -999, not playing sugar beat");
      return;
    }

    if (bg > 400 || bg < 40) {
      safePrintln("BG is out of range, not playing sugar beat");
      return;
    }

    float totalDelay = 0;
    float maxDelay = 3000;
    int maxBeats = 8;

    for (int i = 0; i < maxBeats; i++) {
      float multiplier = 2.5;
      float offset = 80;
      float bgToDelay = (bg * multiplier) - offset; // 40mg/dL = 20ms, 400mg/dL = 920ms

      totalDelay += bgToDelay;
      if (totalDelay > maxDelay) {
        break;
      }

      safePrintln("Playing sugar beat = i:" + String(i) + ", bg:" + String(bg) + ", delay:" + String(bgToDelay));
      playEffect(1);
      delay(bgToDelay);

      bg += vel;
      if (bg > 400) {
        bg = 400;
      } else if (bg < 40) {
        bg = 40;
      }
    }
  }

  void playNoDataAlarm() {
    playEffect(10);
    delay(600);
    playEffect(10);
    delay(600);
    playEffect(10);
    delay(600);

    setToStandbyMode();
  }

  void playUrgentLowAlarm() {
    playEffect(urgentLowEffect);
    delay(1000);

    setToStandbyMode();
  }

  void playUrgentLowSoonAlarm() {
    if (urgentLowSoonEffect == 1001) {
      playQuickeningBeat();
    } else if (urgentLowSoonEffect == 1000) {
      playSugarBeat(latestBg, velocity);
    } else {
      playEffect(urgentLowSoonEffect);
    }

    delay(1000);
    setToStandbyMode();
  }

  void playHighAlarm() {
    if (highBgEffect == 1002) {
      playSlowingBeat();
    } else if (highBgEffect == 1000) {
      playSugarBeat(latestBg, velocity);
    } else {
      playEffect(highBgEffect);
    }

    delay(1000);
    setToStandbyMode();
  }
}
