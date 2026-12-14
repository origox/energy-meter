#include "WifiSetup.h"
#include <Adafruit_SleepyDog.h>
#include <utility/spi_drv.h>

unsigned long wifiReconnectCount = 0;
bool wifiStrongestApScan = false;

// NINA firmware 3.0.2 added SET_SCAN_MODE (0x13). WiFiNINA does not wrap it
// yet, so it is sent by hand. Older firmware answers it with an error reply,
// which is harmless, but we only send it when the firmware supports it.
static const uint8_t SET_SCAN_MODE_CMD = 0x13;
static const uint8_t SCAN_MODE_ALL_CHANNELS = 1;  // ESP-IDF WIFI_ALL_CHANNEL_SCAN

static bool firmwareAtLeast(const char* version, int major, int minor, int patch) {
  int v[3] = {0, 0, 0};
  sscanf(version, "%d.%d.%d", &v[0], &v[1], &v[2]);
  if (v[0] != major) return v[0] > major;
  if (v[1] != minor) return v[1] > minor;
  return v[2] >= patch;
}

// Ask the module to scan every channel and join the strongest AP for the
// SSID, instead of the first one it hears. The setting lives in the module
// and is lost when WiFi.end() resets it, so send it before every begin().
static bool setStrongestApScan() {
  uint8_t mode = SCAN_MODE_ALL_CHANNELS;

  WAIT_FOR_SLAVE_SELECT();
  SpiDrv::sendCmd(SET_SCAN_MODE_CMD, PARAM_NUMS_1);
  SpiDrv::sendParam(&mode, 1, LAST_PARAM);
  // pad to a multiple of 4
  SpiDrv::readChar();
  SpiDrv::readChar();
  SpiDrv::spiSlaveDeselect();

  SpiDrv::waitForSlaveReady();
  SpiDrv::spiSlaveSelect();
  uint8_t data = 0;
  uint8_t dataLen = 0;
  int ok = SpiDrv::waitResponseCmd(SET_SCAN_MODE_CMD, PARAM_NUMS_1, &data, &dataLen);
  SpiDrv::spiSlaveDeselect();
  return ok && data == 1;
}

static void feedWatchdog() {
  Watchdog.reset();
}

void connectToWiFi() {
  wifiReconnectCount++;

  // WiFi.end() holds the NINA module in reset; begin() then reboots it.
  // Calling begin() alone cannot recover a wedged module.
  WiFi.end();
  Watchdog.reset();

  // begin() blocks up to _timeout (library default 50 s); keep it short and
  // let it feed the watchdog while it waits.
  WiFi.setTimeout(10000);
  WiFi.setFeedWatchdogFunc(feedWatchdog);

  // Talking to the module brings it out of reset again (~760 ms).
  const char* fw = WiFi.firmwareVersion();
  Watchdog.reset();
  if (firmwareAtLeast(fw, 3, 0, 2)) {
    wifiStrongestApScan = setStrongestApScan();
  } else {
    wifiStrongestApScan = false;
  }
  if (!wifiStrongestApScan) {
    Serial.print("Strongest-AP scan unavailable (NINA firmware ");
    Serial.print(fw);
    Serial.println(", needs 3.0.2+); joining first AP found");
  }

  Serial.print("Connecting to SSID: ");
  Serial.println(SECRET_SSID);
  WiFi.begin(SECRET_SSID, SECRET_PASS);
  Watchdog.reset();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected, IP: ");
    Serial.print(WiFi.localIP());
    Serial.print(" RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.print(" BSSID: ");
    Serial.println(currentBssid());
  } else {
    Serial.print("WiFi connection failed, status: ");
    Serial.println(WiFi.status());
  }
}

String currentBssid() {
  byte bssid[6];
  WiFi.BSSID(bssid);
  // WiFiNINA returns the BSSID bytes in reverse order.
  char buf[18];
  snprintf(buf, sizeof(buf), "%02x:%02x:%02x:%02x:%02x:%02x",
           bssid[5], bssid[4], bssid[3], bssid[2], bssid[1], bssid[0]);
  return String(buf);
}

bool checkWiFiConnection() {
  if (WiFi.status() == WL_CONNECTED) {
    return true;
  }
  Serial.println("WiFi disconnected. Attempting to reconnect...");
  connectToWiFi();
  return WiFi.status() == WL_CONNECTED;
}
