#include "features.h"

#ifdef FEATURE_BME

#include <Adafruit_BME280.h>
#include <Wire.h>
#include <math.h>

#include "config.h"
#include "drop_invalid.h"
#include "sensesp.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_output.h"

using namespace sensesp;

namespace apagg {

static Adafruit_BME280 bme;
static bool bme_ready = false;
static uint8_t failures = 0;
static unsigned long retry_at = 0;

// Siste gyldige måling. NaN betyr at det ikke finnes noen gyldig verdi.
static float last_temp = NAN;  // Kelvin
static float last_hum = NAN;   // prosent
static float last_pres = NAN;  // Pascal

static const uint8_t kMaxFailures = 5;

static bool init_bme() {
#if BME_ADDR != 0
  return bme.begin(BME_ADDR);
#else
  // Automatisk: BME280 sitter på 0x76 eller 0x77
  return bme.begin(0x76) || bme.begin(0x77);
#endif
}

static void invalidate() {
  last_temp = NAN;
  last_hum = NAN;
  last_pres = NAN;
}

static void read_sensor() {
  if (!bme_ready) {
    invalidate();
    if ((long)(millis() - retry_at) < 0) return;
    retry_at = millis() + 30000;  // ikke prøv oftere enn hvert 30. sekund
    bme_ready = init_bme();
    if (!bme_ready) {
      debugW("BME280 ikke funnet på I2C");
      return;
    }
    debugI("BME280 funnet");
    failures = 0;
  }

  float t = bme.readTemperature();
  float h = bme.readHumidity();
  float p = bme.readPressure();

  // Verdiområder fra databladet
  bool valid = !isnan(t) && !isnan(h) && !isnan(p) && t >= -40 && t <= 85 &&
               h >= 0 && h <= 100 && p >= 30000 && p <= 110000;

  if (valid) {
    failures = 0;
    last_temp = t + 273.15f;  // Signal K bruker Kelvin
    last_hum = h;
    last_pres = p;
    return;
  }

  invalidate();
  failures++;
  if (failures == 1 || failures % kMaxFailures == 0) {
    debugW("BME280: ugyldig måling (%u på rad)", failures);
  }
  if (failures >= kMaxFailures) {
    bme_ready = false;  // start sensoren på nytt ved neste runde
    retry_at = millis();
  }
}

void setup_bme() {
  // Temperaturen leser sensoren, de andre bruker samme måling.
  auto* temp = new RepeatSensor<float>(BME_INTERVAL_MS, []() {
    read_sensor();
    return last_temp;
  });
  auto* hum =
      new RepeatSensor<float>(BME_INTERVAL_MS, []() { return last_hum; });
  auto* pres =
      new RepeatSensor<float>(BME_INTERVAL_MS, []() { return last_pres; });

  temp->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat(String(BME_SK_PREFIX) + ".temperature",
                                     "/sensors/bme/temperature"));
  hum->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat(
          String(BME_SK_PREFIX) + ".relativeHumidity", "/sensors/bme/humidity"));
  pres->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat(String(BME_SK_PREFIX) + ".pressure",
                                     "/sensors/bme/pressure"));
}

}  // namespace apagg

#else

namespace apagg {
void setup_bme() {}
}  // namespace apagg

#endif
