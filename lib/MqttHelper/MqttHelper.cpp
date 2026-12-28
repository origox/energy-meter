#include <MqttHelper.h>
#include <WiFiNINA.h>
#include <WiFiClient.h>  // Changed from WiFiSSLClient for non-SSL connection
#include <OfflineGuard.h>
#include "WifiSetup.h"

WiFiClient wifiClient;  // Use WiFiClient for port 1883 (non-SSL)
PubSubClient client(wifiClient);

static unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 5000;  // Try reconnecting every 5 seconds

// connect() blocks for about 19.5 s when the broker's network drops our
// packets, plus up to 5 s waiting for the MQTT reply. The watchdog allows 16 s.
const unsigned long maxConnectTime = 30000;

unsigned long mqttReconnectCount = 0;

bool reconnect() {
  if (client.connected()) {
    return true;
  }

  // An attempt can block for 10 s or more, so the interval is counted from
  // the end of the last one. Otherwise the next attempt is due immediately.
  if (millis() - lastReconnectAttempt < reconnectInterval) {
    return false;
  }

  if (!checkWiFiConnection()) {
    lastReconnectAttempt = millis();
    return false;
  }

  Serial.print("Attempting MQTT connection...");
  feedWatchdog();
  wifiClient.stop();  // Drop any half-open socket left by a silent disconnect

  beginBlockingCall(maxConnectTime);
  bool connected = client.connect("ArduinoClient", SECRET_MQTT_USERNAME, SECRET_MQTT_PASSWORD);
  endBlockingCall();

  if (connected) {
    Serial.println("connected");
    mqttReconnectCount++;
    client.publish((String(SECRET_MQTT_TOPIC_PREFIX) + "status").c_str(), "online");
    return true;
  }

  Serial.print("failed, rc=");
  Serial.println(client.state());
  lastReconnectAttempt = millis();
  return false;
}

void setupMqtt() {
  client.setServer(SECRET_MQTT_SERVER, SECRET_MQTT_PORT);
  client.setBufferSize(512);  // Increase buffer size for larger P1 messages
  client.setSocketTimeout(5);  // Default 15 s CONNACK wait would trip the watchdog
  reconnect();
}

bool publishReadout(const String& topic, const String& payload) {
  // Drop the value while offline. mqttLoop() owns reconnecting: doing it here
  // would block on every P1 line and keep loop() from ever finishing.
  if (!client.connected()) {
    return false;
  }

  client.loop();  // Maintain the connection

  // Publish and check for success
  bool success = client.publish((String(SECRET_MQTT_TOPIC_PREFIX) + topic).c_str(), payload.c_str());

  if (!success) {
    Serial.print("Failed to publish to topic: ");
    Serial.println(topic);
  }

  return success;
}

bool mqttConnected() {
  return client.connected();
}

void mqttLoop() {
  // Maintain MQTT connection
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
}
