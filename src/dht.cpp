#include "features.h"

#ifdef FEATURE_DHT

#include <DHT.h>

#include "config.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_output.h"

using namespace sensesp;

namespace apagg {

static DHT dht(DHT_PIN, DHT22);

void setup_dht() {
  dht.begin();

  const unsigned int interval = 2000;

  // Signal K bruker Kelvin
  auto* temp = new RepeatSensor<float>(
      interval, []() { return dht.readTemperature() + 273.15f; });
  auto* hum = new RepeatSensor<float>(
      interval, []() { return dht.readHumidity(); });

  temp->connect_to(new SKOutputFloat("environment.lampe.name.temperature",
                                     "/sensors/temp/value"));
  hum->connect_to(new SKOutputFloat("environment.lampe.name.relativeHumidity",
                                    "/sensors/hum/value"));
}

}  // namespace apagg

#else

namespace apagg {
void setup_dht() {}
}  // namespace apagg

#endif
