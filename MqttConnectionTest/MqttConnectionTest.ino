/*
 * Beehive MQTT test
 * Formát zprávy:
 * GUID = 1;ADC0 1383.18;ADC1 1395.65;TEMP0 22.8;TEMP1 22.8;VOLTAGE 3.9;RSSI -90;SNR 10;
 */

#include "config.h"
#include "lora_message.h"

#include <WiFi.h>
#include <WiFiClient.h>
#include <PubSubClient.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <math.h>

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, NTP_OFFSET_SEC);

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

const IPAddress MQTT_HOST_HOME(MQTT_HOME_IP_1, MQTT_HOME_IP_2, MQTT_HOME_IP_3, MQTT_HOME_IP_4);
const IPAddress MQTT_HOST_REMOTE(MQTT_REMOTE_IP_1, MQTT_REMOTE_IP_2, MQTT_REMOTE_IP_3, MQTT_REMOTE_IP_4);

bool isHomeNetwork = false;
bool useFirstGuid = true;
unsigned long lastPublish = 0;
unsigned long lastMqttReconnect = 0;
uint32_t publishCounter = 0;

void mqttPublish(const char* topic, const char* payload, bool retain = false) {
  if (mqtt.connected()) mqtt.publish(topic, payload, retain);
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);

  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++) {
    Serial.println(WiFi.SSID(i));
    if (WiFi.SSID(i).equals(WIFI_SSID_HOME)) {
      n = i;
      break;
    }
  }

  if (WiFi.SSID(n).equals(WIFI_SSID_HOME)) {
    WiFi.begin(WIFI_SSID_HOME, WIFI_PASS_HOME);
    isHomeNetwork = true;
    Serial.println("HOME -> MQTT 192.168.0.107");
  } else {
    WiFi.begin(WIFI_SSID_AWAY, WIFI_PASS_AWAY);
    isHomeNetwork = false;
    Serial.println("EXTERN -> MQTT 81.200.61.57");
  }

  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) Serial.println(WiFi.SSID());
}

void publishDiscoveryForGuid(const char* guid) {
  char availTopic[64];
  snprintf(availTopic, sizeof(availTopic), "%s/gateway/status", MQTT_PREFIX);
  mqttPublish(availTopic, "online", true);

  char configTopic[128];
  snprintf(configTopic, sizeof(configTopic),
           "homeassistant/sensor/%s/%s_message/config", MQTT_PREFIX, guid);

  char stateTopic[96];
  snprintf(stateTopic, sizeof(stateTopic), "%s/%s/message", MQTT_PREFIX, guid);

  char payload[640];
  snprintf(payload, sizeof(payload),
    "{"
      "\"name\":\"LoRa zprava\","
      "\"state_topic\":\"%s\","
      "\"unique_id\":\"%s_%s_message\","
      "\"availability_topic\":\"%s\","
      "\"icon\":\"mdi:message-text\","
      "\"device\":{"
        "\"identifiers\":[\"%s_%s\"],"
        "\"name\":\"Test ul %s\","
        "\"model\":\"MQTT LoRa Simulator\","
        "\"manufacturer\":\"BeehiveWeight\""
      "}"
    "}",
    stateTopic, MQTT_PREFIX, guid, availTopic, MQTT_PREFIX, guid, guid);

  mqttPublish(configTopic, payload, true);
}

void publishDiscovery() {
  publishDiscoveryForGuid(GUID_FIRST);
  publishDiscoveryForGuid(GUID_SECOND);
}

void connectMqtt() {
  if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;

  IPAddress host = isHomeNetwork ? MQTT_HOST_HOME : MQTT_HOST_REMOTE;
  mqtt.setServer(host, MQTT_PORT);
  mqtt.setBufferSize(1024);

  Serial.print("MQTT ");
  Serial.println(host);

  bool ok = (strlen(MQTT_USER) > 0)
    ? mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS)
    : mqtt.connect(MQTT_CLIENT_ID);

  if (ok) {
    Serial.println("MQTT OK");
    publishDiscovery();
  } else {
    Serial.print("MQTT chyba rc=");
    Serial.println(mqtt.state());
  }
}

void publishSimulatedMessage() {
  if (!mqtt.connected()) return;

  publishCounter++;
  float phase = publishCounter * 0.15f;

  LoraPayload p;
  p.guid = useFirstGuid ? GUID_FIRST : GUID_SECOND;
#if SIM_ALTERNATE_GUID
  useFirstGuid = !useFirstGuid;
#endif

  p.adc0    = 1383.18 + 5.0 * sin(phase);
  p.adc1    = 1395.65 + 3.0 * cos(phase);
  p.temp0   = 22.8 + 0.5 * sin(phase * 0.7);
  p.temp1   = 22.8 + 0.3 * cos(phase * 0.5);
  p.voltage = 3.9 + 0.05 * sin(phase * 0.3);
  p.rssi    = -90 + (int)(3 * sin(phase * 0.2));
  p.snr     = 10 + 2 * sin(phase * 0.4);
  p.hasRssi = true;
  p.hasSnr  = true;

  char loraMsg[128];
  buildLoraKeyValueMessage(loraMsg, sizeof(loraMsg), p);

  char topic[64];
  snprintf(topic, sizeof(topic), "%s/%s/message", MQTT_PREFIX, p.guid.c_str());
  mqttPublish(topic, loraMsg);

  timeClient.update();
  Serial.println(timeClient.getFormattedTime());
  Serial.println(loraMsg);
}

void setup() {
  Serial.begin(115200);
  Serial.println("=== MQTT test – LoRa KV format ===");
  connectWiFi();
  timeClient.begin();
  connectMqtt();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
    connectMqtt();
    delay(2000);
    return;
  }
  if (!mqtt.connected()) {
    if (millis() - lastMqttReconnect > 5000) {
      lastMqttReconnect = millis();
      connectMqtt();
    }
  } else {
    mqtt.loop();
  }

  if (millis() - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = millis();
    publishSimulatedMessage();
  }
}
