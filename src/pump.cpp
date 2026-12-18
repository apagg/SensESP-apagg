#include "features.h"

#if defined(FEATURE_PUMP_INPUTS) || defined(FEATURE_RPM)

#include "config.h"
#include "sensesp/sensors/digital_input.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_output.h"
#include "sensesp/transforms/frequency.h"

using namespace sensesp;

namespace apagg {

#ifdef FEATURE_PUMP_INPUTS
static void add_digital_input(uint8_t pin, int number) {
  pinMode(pin, INPUT_PULLDOWN);

  String id = "digital_input" + String(number);
  auto* input = new RepeatSensor<bool>(
      1000, [pin]() { return digitalRead(pin) == HIGH; });

  input->connect_to(new SKOutputBool(
      "sensors." + id + ".value", "/sensors/" + id + "/value",
      new SKMetadata("", ("Digital input " + String(number) + " value").c_str())));
}
#endif

void setup_pump() {
#ifdef FEATURE_PUMP_INPUTS
  add_digital_input(PUMP_IN1_PIN, 1);
  add_digital_input(PUMP_IN2_PIN, 2);
#endif

#ifdef FEATURE_RPM
  // Teller pulser med avbrudd og rapporterer hvert 500 ms.
  const float rpm_multiplier = 1.0 / 6.0;
  const unsigned int rpm_read_delay = 500;

  auto* counter =
      new DigitalInputCounter(RPM_PIN, INPUT_PULLUP, RISING, rpm_read_delay);

  counter
      ->connect_to(new Frequency(rpm_multiplier, "/sensors/engine_rpm/calibrate"))
      ->connect_to(new SKOutputFloat("propulsion.main.revolutions",
                                     "/sensors/engine_rpm/sk"));
#endif
}

}  // namespace apagg

#else

namespace apagg {
void setup_pump() {}
}  // namespace apagg

#endif
