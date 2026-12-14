#ifndef LORA_MESSAGE_H
#define LORA_MESSAGE_H

#include <Arduino.h>

struct LoraPayload {
  String guid;
  double adc0 = 0;
  double adc1 = 0;
  double temp0 = 0;
  double temp1 = 0;
  double voltage = 0;
  double rssi = 0;
  double snr = 0;
  bool hasRssi = false;
  bool hasSnr = false;
};

inline String trimField(const String& s) {
  String t = s;
  t.trim();
  return t;
}

inline double fieldValueAfterKey(const String& pair, const char* key) {
  if (!pair.startsWith(key)) return 0;
  return trimField(pair.substring(strlen(key))).toDouble();
}

// Parsování: GUID = 1;ADC0 1383.18;ADC1 1395.65;TEMP0 22.8;...
inline bool parseLoraKeyValueMessage(const String& recv, LoraPayload& out) {
  out = LoraPayload();
  String msg = recv;
  msg.trim();
  while (msg.length() > 0 && msg.charAt(msg.length() - 1) == ';') {
    msg.remove(msg.length() - 1);
  }
  if (!msg.startsWith("GUID")) return false;

  int start = 0;
  while (start < (int)msg.length()) {
    int sep = msg.indexOf(';', start);
    if (sep < 0) sep = msg.length();
    String pair = msg.substring(start, sep);
    pair.trim();
    start = sep + 1;
    if (pair.length() == 0) continue;

    if (pair.startsWith("GUID")) {
      int eq = pair.indexOf('=');
      if (eq >= 0) out.guid = trimField(pair.substring(eq + 1));
      else out.guid = trimField(pair.substring(4));
    } else if (pair.startsWith("ADC0")) {
      out.adc0 = fieldValueAfterKey(pair, "ADC0");
    } else if (pair.startsWith("ADC1")) {
      out.adc1 = fieldValueAfterKey(pair, "ADC1");
    } else if (pair.startsWith("TEMP0")) {
      out.temp0 = fieldValueAfterKey(pair, "TEMP0");
    } else if (pair.startsWith("TEMP1")) {
      out.temp1 = fieldValueAfterKey(pair, "TEMP1");
    } else if (pair.startsWith("VOLTAGE")) {
      out.voltage = fieldValueAfterKey(pair, "VOLTAGE");
    } else if (pair.startsWith("RSSI")) {
      out.rssi = fieldValueAfterKey(pair, "RSSI");
      out.hasRssi = true;
    } else if (pair.startsWith("SNR")) {
      out.snr = fieldValueAfterKey(pair, "SNR");
      out.hasSnr = true;
    }
  }
  return out.guid.length() > 0;
}

// Sestavení zprávy ve stejném formátu
inline void buildLoraKeyValueMessage(char* buf, size_t bufSize, const LoraPayload& p) {
  snprintf(buf, bufSize,
           "GUID = %s;ADC0 %.2f;ADC1 %.2f;TEMP0 %.1f;TEMP1 %.1f;VOLTAGE %.1f;RSSI %.0f;SNR %.0f;",
           p.guid.c_str(), p.adc0, p.adc1, p.temp0, p.temp1, p.voltage, p.rssi, p.snr);
}

inline bool isValidLoraKeyValueMessage(const String& recv) {
  if (recv.length() < 40 || recv.length() > 160) return false;
  if (!recv.startsWith("GUID")) return false;
  if (recv.indexOf("ADC0") < 0 || recv.indexOf("ADC1") < 0) return false;
  if (recv.indexOf("VOLTAGE") < 0) return false;
  return true;
}

#endif
