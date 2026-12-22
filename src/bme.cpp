#include "features.h"

#ifdef FEATURE_BME

// BME280, BME680 (og BMP280, uten fuktighet) på I2C. Brikketypen finnes
// automatisk ved å lese ID-registeret (0xD0), så samme firmware passer til alle.

#include <Adafruit_BME280.h>
#include <Adafruit_BME680.h>
#include <Wire.h>
#include <math.h>

#include "config.h"
#include "drop_invalid.h"
#include "sensesp.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_output.h"

using namespace sensesp;

namespace apagg {

enum class Chip : uint8_t { NONE, BME280, BME680 };

static Adafruit_BME280 bme280;
static Adafruit_BME680 bme680;
static Chip chip = Chip::NONE;
static bool has_humidity = true;
static uint8_t failures = 0;
static unsigned long retry_at = 0;

// Siste gyldige måling. NaN betyr at det ikke finnes noen gyldig verdi.
static float last_temp = NAN;  // Kelvin
static float last_hum = NAN;   // prosent
static float last_pres = NAN;  // Pascal
static float last_gas = NAN;   // ohm (bare BME680)

static const uint8_t kMaxFailures = 5;

// Leser ID-registeret. Gir -1 hvis ingen svarer på adressen.
static int read_chip_id(uint8_t addr) {
  Wire.beginTransmission(addr);
  Wire.write((uint8_t)0xD0);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((int)addr, 1) != 1) return -1;
  return Wire.read();
}

static bool init_sensor() {
  const uint8_t addresses[2] = {(uint8_t)(BME_ADDR != 0 ? BME_ADDR : 0x76),
                                0x77};
  const int count = (BME_ADDR != 0) ? 1 : 2;

  for (int i = 0; i < count; i++) {
    uint8_t addr = addresses[i];
    int id = read_chip_id(addr);
    if (id < 0) continue;

    if (id == 0x61) {  // BME680
      if (!bme680.begin(addr)) continue;
      bme680.setTemperatureOversampling(BME680_OS_8X);
      bme680.setHumidityOversampling(BME680_OS_2X);
      bme680.setPressureOversampling(BME680_OS_4X);
      bme680.setIIRFilterSize(BME680_FILTER_SIZE_3);
      bme680.setGasHeater(320, 150);  // 320 °C i 150 ms
      chip = Chip::BME680;
      has_humidity = true;
      debugI("BME680 funnet på 0x%02X", addr);
      return true;
    }

    if (id == 0x60 || (id >= 0x56 && id <= 0x58)) {  // BME280 eller BMP280
      if (!bme280.begin(addr)) continue;
      chip = Chip::BME280;
      has_humidity = (id == 0x60);
      debugI("%s funnet på 0x%02X", has_humidity ? "BME280" : "BMP280", addr);
      return true;
    }

    debugW("Ukjent I2C-brikke på 0x%02X (ID 0x%02X)", addr, id);
  }
  return false;
}

static void invalidate() {
  last_temp = NAN;
  last_hum = NAN;
  last_pres = NAN;
  last_gas = NAN;
}

static bool read_values(float& t, float& h, float& p, float& g) {
  if (chip == Chip::BME680) {
    // Blokkerer i ca. 0,2 sekunder mens gassfølerens varmeelement kjører.
    if (!bme680.performReading()) return false;
    t = bme680.temperature;
    h = bme680.humidity;
    p = bme680.pressure;
    g = bme680.gas_resistance;
    return true;
  }
  t = bme280.readTemperature();
  h = has_humidity ? bme280.readHumidity() : NAN;
  p = bme280.readPressure();
  g = NAN;
  return true;
}

static void read_sensor() {
  if (chip == Chip::NONE) {
    invalidate();
    if ((long)(millis() - retry_at) < 0) return;
    retry_at = millis() + 30000;  // ikke prøv oftere enn hvert 30. sekund
    if (!init_sensor()) {
      debugW("BME/BMP-sensor ikke funnet på I2C");
      return;
    }
    failures = 0;
  }

  float t = NAN, h = NAN, p = NAN, g = NAN;
  bool ok = read_values(t, h, p, g);

  // Verdiområder fra databladet
  bool valid = ok && !isnan(t) && t >= -40 && t <= 85 && !isnan(p) &&
               p >= 30000 && p <= 110000 &&
               (!has_humidity || (!isnan(h) && h >= 0 && h <= 100));

  if (valid) {
    failures = 0;
    last_temp = t + 273.15f;  // Signal K bruker Kelvin
    last_hum = has_humidity ? h : NAN;
    last_pres = p;
    last_gas = (chip == Chip::BME680 && !isnan(g) && g > 0) ? g : NAN;
    return;
  }

  invalidate();
  failures++;
  if (failures == 1 || failures % kMaxFailures == 0) {
    debugW("BME: ugyldig måling (%u på rad)", failures);
  }
  if (failures >= kMaxFailures) {
    chip = Chip::NONE;  // finn og start sensoren på nytt ved neste runde
    retry_at = millis();
  }
}

void setup_bme() {
  Wire.begin();

  // Temperaturen leser sensoren, de andre bruker samme måling.
  auto* temp = new RepeatSensor<float>(BME_INTERVAL_MS, []() {
    read_sensor();
    return last_temp;
  });
  auto* hum =
      new RepeatSensor<float>(BME_INTERVAL_MS, []() { return last_hum; });
  auto* pres =
      new RepeatSensor<float>(BME_INTERVAL_MS, []() { return last_pres; });
  auto* gas =
      new RepeatSensor<float>(BME_INTERVAL_MS, []() { return last_gas; });

  temp->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat(String(BME_SK_PREFIX) + ".temperature",
                                     "/sensors/bme/temperature"));
  hum->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat(
          String(BME_SK_PREFIX) + ".relativeHumidity", "/sensors/bme/humidity"));
  pres->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat(String(BME_SK_PREFIX) + ".pressure",
                                     "/sensors/bme/pressure"));
  // Bare BME680 gir gassmotstand. For andre brikker er verdien NaN og forkastes.
  gas->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat(String(BME_SK_PREFIX) + ".gasResistance",
                                     "/sensors/bme/gas"));
}

}  // namespace apagg

#else

namespace apagg {
void setup_bme() {}
}  // namespace apagg

#endif
