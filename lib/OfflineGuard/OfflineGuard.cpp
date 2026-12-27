#include "OfflineGuard.h"
#include <Arduino.h>
#include <Adafruit_SleepyDog.h>

static unsigned long lastOnlineTime = 0;

void markOnline() {
  lastOnlineTime = millis();
}

void feedWatchdog() {
  if (millis() - lastOnlineTime >= maxOfflineTime) {
    Serial.println("No heartbeat delivered for 10 minutes - rebooting");
    Serial.flush();
    NVIC_SystemReset();
  }
  Watchdog.reset();
}
