#pragma once

// ESPHome port LoraReceiver-HomeAssistant/lora_message.h.
// Format: GUID = 1;ADC0 1383.18;ADC1 1395.65;TEMP0 22.8;TEMP1 22.8;VOLTAGE 3.9;RSSI -90;SNR 10;

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>

struct LoraPayload {
  std::string guid;
  double adc0 = 0;
  double adc1 = 0;
  double temp0 = 0;
  double temp1 = 0;
  double voltage = 0;
  double rssi = 0;
  double snr = 0;
  bool has_rssi = false;
  bool has_snr = false;
};

inline bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\0'; }

inline std::string trim_copy(const std::string &s) {
  size_t begin = 0;
  while (begin < s.size() && is_space(s[begin])) begin++;
  size_t end = s.size();
  while (end > begin && is_space(s[end - 1])) end--;
  return s.substr(begin, end - begin);
}

inline bool starts_with(const std::string &s, const char *key) {
  size_t n = strlen(key);
  return s.size() >= n && s.compare(0, n, key) == 0;
}

inline double value_after_key(const std::string &pair, const char *key) {
  return strtod(trim_copy(pair.substr(strlen(key))).c_str(), nullptr);
}

// Delka 40-160, zacatek GUID, povinne ADC0, ADC1 a VOLTAGE. Stejne jako isValid + parse.
inline bool parse_lora_message(const uint8_t *data, size_t len, LoraPayload &out) {
  out = LoraPayload();
  if (data == nullptr) return false;

  std::string msg = trim_copy(std::string(reinterpret_cast<const char *>(data), len));
  while (!msg.empty() && msg.back() == ';') msg.pop_back();
  if (msg.size() < 40 || msg.size() > 160) return false;
  if (!starts_with(msg, "GUID")) return false;
  if (msg.find("ADC0") == std::string::npos) return false;
  if (msg.find("ADC1") == std::string::npos) return false;
  if (msg.find("VOLTAGE") == std::string::npos) return false;

  size_t start = 0;
  while (start < msg.size()) {
    size_t sep = msg.find(';', start);
    if (sep == std::string::npos) sep = msg.size();
    std::string pair = trim_copy(msg.substr(start, sep - start));
    start = sep + 1;
    if (pair.empty()) continue;

    if (starts_with(pair, "GUID")) {
      size_t eq = pair.find('=');
      if (eq != std::string::npos) out.guid = trim_copy(pair.substr(eq + 1));
      else out.guid = trim_copy(pair.substr(4));
    } else if (starts_with(pair, "ADC0")) {
      out.adc0 = value_after_key(pair, "ADC0");
    } else if (starts_with(pair, "ADC1")) {
      out.adc1 = value_after_key(pair, "ADC1");
    } else if (starts_with(pair, "TEMP0")) {
      out.temp0 = value_after_key(pair, "TEMP0");
    } else if (starts_with(pair, "TEMP1")) {
      out.temp1 = value_after_key(pair, "TEMP1");
    } else if (starts_with(pair, "VOLTAGE")) {
      out.voltage = value_after_key(pair, "VOLTAGE");
    } else if (starts_with(pair, "RSSI")) {
      out.rssi = value_after_key(pair, "RSSI");
      out.has_rssi = true;
    } else if (starts_with(pair, "SNR")) {
      out.snr = value_after_key(pair, "SNR");
      out.has_snr = true;
    }
  }
  return !out.guid.empty();
}
