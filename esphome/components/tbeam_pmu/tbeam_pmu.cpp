#include "tbeam_pmu.h"

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace tbeam_pmu {

static const char *const TAG = "tbeam_pmu";

static const uint8_t AXP192_CHIP_ID = 0x03;
static const uint8_t AXP2101_CHIP_ID = 0x4A;

float TBeamPmu::get_setup_priority() const { return setup_priority::BUS - 1.0f; }

void TBeamPmu::setup() {
  uint8_t chip = 0;
  if (!this->read_byte(0x03, &chip)) {
    ESP_LOGW(TAG, "PMU 0x34 neodpovida, LoRa musi mit vlastni napajeni");
    return;
  }

  bool ok = false;
  if (chip == AXP192_CHIP_ID) {
    ok = this->enable_axp192();
  } else if (chip == AXP2101_CHIP_ID) {
    ok = this->enable_axp2101();
  } else {
    ESP_LOGW(TAG, "neznamy PMU chip 0x%02X", chip);
    return;
  }

  if (ok) {
    delay(20);
  }
}

bool TBeamPmu::enable_axp192() {
  // 0x28: horna polovina je LDO2, 0xF = 3.3 V. LDO3 (GPS) se nemeni.
  uint8_t voltage = 0;
  uint8_t enable = 0;
  if (!this->read_byte(0x28, &voltage) || !this->read_byte(0x12, &enable)) {
    ESP_LOGE(TAG, "AXP192 cteni registru selhalo");
    return false;
  }
  voltage = (voltage & 0x0F) | 0xF0;
  enable |= 0x04;  // bit 2 = LDO2, ostatni vetve (vcetne DCDC1 pro ESP) zustavaji
  if (!this->write_byte(0x28, voltage) || !this->write_byte(0x12, enable)) {
    ESP_LOGE(TAG, "AXP192 zapis LDO2 selhal");
    return false;
  }
  ESP_LOGI(TAG, "AXP192: LDO2 3.3 V (LoRa)");
  return true;
}

bool TBeamPmu::enable_axp2101() {
  // 0x93: ALDO2, 0x1C = 3.3 V. 0x90 bit 1 zapina ALDO2. GPS (ALDO3) zustava vypnute.
  // Bez NTC bere AXP2101 plovouci TS jako teplotu mimo rozsah a po par minutach
  // vypne napajeni (displej zhasne). Zapis je stejny jako XPowersLib
  // disableTSPinMeasure: reg 0x50 bit 4 = externi vstup, proudovy zdroj vypnuty,
  // ADC kanal TS (reg 0x30 bit 1) vypnuty. DCDC1 (ESP) se nemeni.
  uint8_t enable = 0;
  uint8_t ts = 0;
  uint8_t adc = 0;
  if (!this->read_byte(0x90, &enable) || !this->read_byte(0x50, &ts) || !this->read_byte(0x30, &adc)) {
    ESP_LOGE(TAG, "AXP2101 cteni registru selhalo");
    return false;
  }
  ts = (ts & 0xF0) | 0x10;
  adc &= ~0x02;
  enable |= 0x02;
  if (!this->write_byte(0x50, ts) || !this->write_byte(0x30, adc) || !this->write_byte(0x93, 0x1C) ||
      !this->write_byte(0x90, enable)) {
    ESP_LOGE(TAG, "AXP2101 zapis registru selhal");
    return false;
  }
  ESP_LOGI(TAG, "AXP2101: ALDO2 3.3 V (LoRa), TS mereni vypnuto");
  return true;
}

}  // namespace tbeam_pmu
}  // namespace esphome
