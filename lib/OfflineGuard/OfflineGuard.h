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

#endif // OFFLINE_GUARD_H
