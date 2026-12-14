/*
 * LoRa gateway → Home Assistant přes Nabu Casa webhook.
 * MQTT se nepoužívá.
 *
 * OLED:
 *   WiFi OK / WiFi OFF
 *   název sítě
 *   TX HH:MM:SS   (čas posledního úspěšného POST)
 */

#include "board_def.h"
#include "config.h"
#include "lora_message.h"

#include <SPI.h>
#include <LoRa.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, NTP_OFFSET_SEC);

OLED_CLASS_OBJ display(OLED_ADDRESS, OLED_SDA, OLED_SCL);

char lastSendTime[9] = "--:--:--";
unsigned long lastWifiTry = 0;

void refreshOled() {
  display.clear();
  display.setFont(ArialMT_Plain_16);
  display.setTextAlignment(TEXT_ALIGN_LEFT);

  bool wifiOk = (WiFi.status() == WL_CONNECTED);
  display.drawString(0, 0, wifiOk ? "WiFi OK" : "WiFi OFF");
  display.drawString(0, 18, wifiOk ? WiFi.SSID() : "-");

  char txLine[20];
  snprintf(txLine, sizeof(txLine), "TX %s", lastSendTime);
  display.drawString(0, 40, txLine);
  display.display();
}

void markDataSent() {
  timeClient.update();
  String t = timeClient.getFormattedTime();
  t.substring(0, 8).toCharArray(lastSendTime, sizeof(lastSendTime));
  refreshOled();
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);

  int n = WiFi.scanNetworks();
  bool home = false;
  for (int i = 0; i < n; i++) {
    if (WiFi.SSID(i).equals(WIFI_SSID_HOME)) {
      home = true;
      break;
    }
  }

  if (home) {
    WiFi.begin(WIFI_SSID_HOME, WIFI_PASS_HOME);
    Serial.println("WiFi HOME");
  } else {
    WiFi.begin(WIFI_SSID_AWAY, WIFI_PASS_AWAY);
    Serial.println("WiFi EXTERN");
  }

  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(WiFi.SSID());
    timeClient.begin();
  }
  refreshOled();
}

// POST JSON na Nabu Casa cloudhook. true = HTTP 2xx.
bool postWebhook(const LoraPayload& p) {
  if (WiFi.status() != WL_CONNECTED) return false;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setTimeout(10000);
  if (!http.begin(client, WEBHOOK_URL)) {
    Serial.println("Webhook begin selhal");
    return false;
  }
  http.addHeader("Content-Type", "application/json");

  char body[384];
  snprintf(body, sizeof(body),
           "{\"secret\":\"%s\",\"guid\":\"%s\",\"adc0\":%.2f,\"adc1\":%.2f,"
           "\"temp0\":%.1f,\"temp1\":%.1f,\"voltage\":%.2f,\"rssi\":%.0f,\"snr\":%.0f}",
           WEBHOOK_SECRET, p.guid.c_str(), p.adc0, p.adc1,
           p.temp0, p.temp1, p.voltage, p.rssi, p.snr);

  int code = http.POST((uint8_t*)body, strlen(body));
  http.end();

  Serial.print("Webhook HTTP ");
  Serial.println(code);
  Serial.println(body);
  return code >= 200 && code < 300;
}

void processValidMessage(const String& recv) {
  LoraPayload p;
  if (!parseLoraKeyValueMessage(recv, p)) {
    Serial.println("Parse selhal");
    return;
  }
  if (!p.guid.equals(GUID_FIRST) && !p.guid.equals(GUID_SECOND)) return;
  if (!p.hasRssi) p.rssi = LoRa.packetRssi();
  if (!p.hasSnr) p.snr = LoRa.packetSnr();

  if (postWebhook(p)) markDataSent();
}

void setup() {
  Serial.begin(115200);

  if (OLED_RST > 0) {
    pinMode(OLED_RST, OUTPUT);
    digitalWrite(OLED_RST, HIGH);
    delay(100);
    digitalWrite(OLED_RST, LOW);
    delay(100);
    digitalWrite(OLED_RST, HIGH);
  }

  display.init();
  display.flipScreenVertically();
  display.clear();
  display.setFont(ArialMT_Plain_16);
  display.setTextAlignment(TEXT_ALIGN_LEFT);
  display.drawString(0, 20, "Beehive");
  display.display();
  delay(800);

  SPI.begin(CONFIG_CLK, CONFIG_MISO, CONFIG_MOSI, CONFIG_NSS);
  LoRa.setPins(CONFIG_NSS, CONFIG_RST, CONFIG_DIO0);
  if (!LoRa.begin(BAND)) {
    Serial.println("LoRa init selhalo");
    while (1) delay(1000);
  }

  connectWiFi();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - lastWifiTry > 15000) {
      lastWifiTry = millis();
      connectWiFi();
    }
    refreshOled();
    delay(500);
    return;
  }

  if (!LoRa.parsePacket()) return;

  String recv;
  while (LoRa.available()) recv += (char)LoRa.read();

  timeClient.update();
  Serial.println(timeClient.getFormattedTime());
  Serial.println(recv);

  if (!isValidLoraKeyValueMessage(recv)) {
    Serial.println("BAD MESSAGE");
    return;
  }
  processValidMessage(recv);
}
