#ifndef OFFLINE_GUARD_H
#define OFFLINE_GUARD_H

// Reboot if no heartbeat has reached the broker for this long. Catches the
// case where the code still runs but WiFi/MQTT never come back.
const unsigned long maxOfflineTime = 600000;  // 10 minutes

void markOnline();  // Call when a heartbeat has been delivered

// Feeds the hardware watchdog, or reboots once maxOfflineTime has passed.
// Always use this instead of Watchdog.reset(): code that keeps the watchdog
// happy while it retries must not be able to postpone the offline reboot.
void feedWatchdog();

// Bracket a library call that can block longer than the 16 s watchdog without
// feeding it. The SysTick interrupt feeds it meanwhile, but only for maxMs: a
// call that never returns still ends in a watchdog reset, 16 s after that.
void beginBlockingCall(unsigned long maxMs);
void endBlockingCall();

#endif // OFFLINE_GUARD_H
