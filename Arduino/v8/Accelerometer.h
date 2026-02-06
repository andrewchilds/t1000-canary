#ifndef ACCELEROMETER_H
#define ACCELEROMETER_H

#include <Arduino.h>

extern int accelerometerInterruptTriggered;

namespace Accelerometer {
    void init();
    uint32_t getStepCounts();
    bool isTapped();
    void resetStepCounter();
    void addAccelDiff();
    int getAccelDiff();
    void enableMovementInterrupt();
    void disableMovementInterrupt();
    // void interruptHandler();
    // void checkForInterrupt();

    void enableSleepMode();
}

#endif // ACCELEROMETER_H
