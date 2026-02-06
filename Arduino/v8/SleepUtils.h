#ifndef SLEEP_UTILS_H
#define SLEEP_UTILS_H

int calculateSleepTimeInSeconds();
void configureUnusedRTCPins();
void ensureBacklightIsOffDuringDeepSleep();
bool canGoToLightSleep();
void goToLightSleep(int milliseconds);
void goToSleep(int timeOverride = 0);
void sleepUntilMovement();
void goToBigSleep();
void enterBootloaderMode();

#endif // SLEEP_UTILS_H
