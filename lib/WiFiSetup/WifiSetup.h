#ifndef WIFI_SETUP_H
#define WIFI_SETUP_H

#include <SPI.h>
#include <WiFiNINA.h>
#include <arduino_secrets.h> // Include secrets file

extern unsigned long wifiReconnectCount;
extern bool wifiStrongestApScan;  // true when the module joins the strongest AP

void connectToWiFi();
bool checkWiFiConnection();  // Reconnects if needed; returns true when connected
String currentBssid();       // MAC of the access point we are joined to

#endif // WIFI_SETUP_H
