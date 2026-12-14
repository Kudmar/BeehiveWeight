#pragma once

#include "esphome/components/i2c/i2c.h"
#include "esphome/core/component.h"

namespace esphome {
namespace tbeam_pmu {

// Zapne napajeni SX127x na LilyGO T-Beam. V1.0/V1.1 ma AXP192 (LDO2),
// V1.2 ma AXP2101 (ALDO2). Bez toho radio na T-Beamu neodpovi.
class TBeamPmu : public Component, public i2c::I2CDevice {
 public:
  void setup() override;
  float get_setup_priority() const override;

 protected:
  bool enable_axp192();
  bool enable_axp2101();
};

}  // namespace tbeam_pmu
}  // namespace esphome
