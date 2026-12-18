#include "features.h"

#ifdef FEATURE_ONEWIRE

#include "config.h"
#include "sensesp/signalk/signalk_output.h"
#include "sensesp/system/lambda_consumer.h"
#include "sensesp/transforms/linear.h"
#include "sensesp_onewire/onewire_temperature.h"

using namespace sensesp;

namespace apagg {

void setup_onewire() {
  auto* dts = new DallasTemperatureSensors(ONEWIRE_PIN);
  const unsigned int read_delay = 500;

  for (int i = 1; i <= 4; i++) {
    String id = "/onewire_" + String(i);

    auto* temp = new OneWireTemperature(dts, read_delay, id + "/oneWire");

    temp->connect_to(new Linear(1.0, 0.0, id + "/linear"))
        ->connect_to(new SKOutputFloat(
            "environment.onewire_" + String(i) + ".temperature",
            id + "/skPath"));

#ifdef FEATURE_OLED
    // Den første føleren vises også på skjermen
    if (i == 1) {
      temp->connect_to(new LambdaConsumer<float>([](float kelvin) {
        display_text("Temp kjol", String(kelvin - 273.15f, 1).c_str());
      }));
    }
#endif
  }
}

}  // namespace apagg

#else

namespace apagg {
void setup_onewire() {}
}  // namespace apagg

#endif
