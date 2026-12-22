#include "features.h"

#ifdef FEATURE_ADS

#include <Adafruit_ADS1X15.h>

#include "config.h"
#include "sensesp.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_output.h"
#include "sensesp/transforms/linear.h"

using namespace sensesp;

namespace apagg {

static Adafruit_ADS1115 ads;

void setup_ads() {
  if (!ads.begin()) {
    debugE("ADS1115 ikke funnet på I2C");
    return;
  }

  for (uint8_t ch = 0; ch < 4; ch++) {
    if (!(ADS_CHANNELS & (1 << ch))) continue;

    String name = "A" + String(ch);
    auto* sensor = new RepeatSensor<float>(
        ADS_INTERVAL_MS, [ch]() { return (float)ads.readADC_SingleEnded(ch); });

    sensor
        ->connect_to(new Linear(
            ADS_SCALE, 0,
            String(ADS_CFG_LINEAR_PREFIX) + name + ADS_CFG_LINEAR_SUFFIX))
        ->connect_to(new SKOutputFloat(
            String(ADS_SK_PREFIX) + "." + name,
            String(ADS_CFG_PATH_PREFIX) + name + ADS_CFG_PATH_SUFFIX));
  }
}

}  // namespace apagg

#else

namespace apagg {
void setup_ads() {}
}  // namespace apagg

#endif
