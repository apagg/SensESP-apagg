#pragma once

#include <math.h>

#include "sensesp/transforms/transform.h"

namespace apagg {

// Slipper bare gjennom gyldige verdier. NaN stoppes her, så Signal K og
// databasen aldri får null.
class DropInvalid : public sensesp::Transform<float, float> {
 public:
  DropInvalid() : sensesp::Transform<float, float>("") {}
  void set_input(float value, uint8_t input_channel = 0) override {
    if (!isnan(value)) {
      this->emit(value);
    }
  }
};

}  // namespace apagg
