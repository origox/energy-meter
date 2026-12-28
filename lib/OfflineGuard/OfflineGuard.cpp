#include "OfflineGuard.h"
#include <Arduino.h>
#include <Adafruit_SleepyDog.h>

static unsigned long lastOnlineTime = 0;
static volatile unsigned long blockingMsLeft = 0;  // Counted down by sysTickHook()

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

void beginBlockingCall(unsigned long maxMs) {
  feedWatchdog();
  blockingMsLeft = maxMs;
}

void endBlockingCall() {
  blockingMsLeft = 0;
  feedWatchdog();
}

// Called by the Arduino core every millisecond, from the SysTick interrupt.
// Returning 0 lets the core do its normal tick handling (millis() etc.).
extern "C" int sysTickHook(void) {
  if (blockingMsLeft > 0) {
    blockingMsLeft--;
    if (blockingMsLeft % 1000 == 0) {
      Watchdog.reset();
    }
  }
  return 0;
}
