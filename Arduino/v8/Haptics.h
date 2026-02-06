#ifndef HAPTICS_H
#define HAPTICS_H

#include <Arduino.h>

namespace Haptics {
    void setToStandbyMode();
    void init();
    void playEffect(uint8_t effect);
    void playNoDataAlarm();
    void playUrgentLowAlarm();
    void playUrgentLowSoonAlarm();
    void playHighAlarm();
    void playSugarBeat(float bg, float vel);
    void playQuickeningBeat();
    void playSlowingBeat();
}

#endif // HAPTICS_H
