#include "features.h"

#ifdef FEATURE_DHT

#include <DHT.h>
#include <math.h>

#include "config.h"
#include "sensesp.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_output.h"
#include "sensesp/transforms/transform.h"

using namespace sensesp;

namespace apagg {

static DHT dht(DHT_PIN, DHT22);

// Antall mislykkede målinger på rad før vi prøver å vekke sensoren.
static const uint8_t kMaxFailures = 5;
// DHT22 trenger minst 2 sekunder mellom målinger. Vi bruker litt margin.
static const unsigned int kReadInterval = 2500;

static float last_temp = NAN;  // Kelvin
static float last_hum = NAN;
static uint8_t failures = 0;
static unsigned long hold_off_until = 0;

// Slipper bare gjennom gyldige verdier. Alt som er NaN stoppes her, så
// Signal K og databasen aldri får null.
class DropInvalid : public Transform<float, float> {
 public:
  DropInvalid() : Transform<float, float>("") {}
  void set_input(float value, uint8_t input_channel = 0) override {
    if (!isnan(value)) {
      this->emit(value);
    }
  }
};

// Vekk en sensor som har låst seg. Hvis DHT_POWER_PIN er satt, slås
// strømmen til sensoren av og på. Ellers startes bare kommunikasjonen på nytt.
static void recover() {
  debugW("DHT22 svarer ikke, prøver å vekke den");
#if DHT_POWER_PIN >= 0
  digitalWrite(DHT_POWER_PIN, LOW);
  delay(500);
  digitalWrite(DHT_POWER_PIN, HIGH);
#endif
  dht.begin();
  failures = 0;
  hold_off_until = millis() + 3000;  // gi sensoren tid til å starte
}

static void read_sensor() {
  if ((long)(millis() - hold_off_until) < 0) {
    last_temp = NAN;
    last_hum = NAN;
    return;
  }

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  // DHT22 er spesifisert for -40..80 °C og 0..100 % RH
  bool valid = !isnan(h) && !isnan(t) && t >= -40 && t <= 80 && h >= 0 &&
               h <= 100;

  if (valid) {
    failures = 0;
    last_temp = t + 273.15f;  // Signal K bruker Kelvin
    last_hum = h;
    return;
  }

  last_temp = NAN;
  last_hum = NAN;
  failures++;
  if (failures == 1 || failures % kMaxFailures == 0) {
    debugW("DHT22: ugyldig måling (%u på rad)", failures);
  }
  if (failures >= kMaxFailures) {
    recover();
  }
}

void setup_dht() {
#if DHT_POWER_PIN >= 0
  pinMode(DHT_POWER_PIN, OUTPUT);
  digitalWrite(DHT_POWER_PIN, HIGH);
  delay(100);
#endif
  dht.begin();

  // Temperaturen leser sensoren, fuktigheten bruker samme måling.
  auto* temp = new RepeatSensor<float>(kReadInterval, []() {
    read_sensor();
    return last_temp;
  });
  auto* hum =
      new RepeatSensor<float>(kReadInterval, []() { return last_hum; });

  temp->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat("environment.lampe.name.temperature",
                                     "/sensors/temp/value"));
  hum->connect_to(new DropInvalid())
      ->connect_to(new SKOutputFloat("environment.lampe.name.relativeHumidity",
                                     "/sensors/hum/value"));
}

}  // namespace apagg

#else

namespace apagg {
void setup_dht() {}
}  // namespace apagg

#endif
