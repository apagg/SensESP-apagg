#include "features.h"

#ifdef FEATURE_LAMP

// Lampe som gir hvitt lys på dagen og rødt lys på natten. PIR-sensoren slår
// lyset på, og environment.mode fra Signal K avgjør om det er natt eller dag.

#include <Adafruit_NeoPixel.h>

#include "config.h"
#include "sensesp.h"
#include "sensesp/sensors/sensor.h"
#include "sensesp/signalk/signalk_listener.h"
#include "sensesp/signalk/signalk_output.h"
#include "sensesp/signalk/signalk_value_listener.h"
#include "sensesp/system/lambda_consumer.h"
#include "sensesp/transforms/lambda_transform.h"

using namespace sensesp;

namespace apagg {

static Adafruit_NeoPixel strip(NUM_PIXELS, PIN_WS2812B, NEO_GRB + NEO_KHZ800);

static String day_night = "day";
static unsigned long on_until = 0;
static bool lit = false;
static uint32_t current_color = 0;

static void set_color(uint32_t color) {
  if (color == current_color) return;  // ikke oppdater stripen hvis ingenting er endret
  current_color = color;
  strip.fill(color);
  strip.show();
}

// Kalles for hver PIR-måling.
static bool update_light(bool motion, float seconds, int strength_day,
                         int strength_night) {
  unsigned long now = millis();

  if (motion) {
    on_until = now + (unsigned long)(seconds * 1000);
    lit = true;
  }
  // Differansen som fortegnsverdi tåler at millis() går rundt.
  if (lit && (long)(on_until - now) <= 0) lit = false;

  if (!lit) {
    set_color(0);
  } else if (day_night == "night") {
    set_color(strip.Color(strength_night, 0, 0));
  } else {
    set_color(strip.Color(strength_day, strength_day, strength_day));
  }
  return motion;
}

void setup_lamp() {
  strip.begin();
  strip.clear();
  strip.show();

  pinMode(PIR_PIN, INPUT_PULLDOWN);
  auto* pir = new RepeatSensor<bool>(
      250, []() { return digitalRead(PIR_PIN) == HIGH; });

  const ParamInfo* params = new ParamInfo[3]{{"time", "Time on (s)"},
                                             {"s_day", "Strength day"},
                                             {"s_night", "Strength night"}};

  auto* light = new LambdaTransform<bool, bool, float, int, int>(
      update_light, 60, 255, 50, params, "/light/parameters");
  light->set_description(
      "Set the time for light to be on and the strength of the light");
  pir->connect_to(light);

  pir->connect_to(new SKOutputBool("sensors.pir.name.value", "/sensors/pir/value",
                                   new SKMetadata("", "PIR input value")));

  // Lytt etter dag/natt fra Signal K
  auto* mode = new StringSKListener("environment.mode", 1000);
  mode->connect_to(new LambdaConsumer<String>([](String value) {
    day_night = value;
    debugD("environment.mode: %s", value.c_str());
  }));
}

}  // namespace apagg

#else

namespace apagg {
void setup_lamp() {}
}  // namespace apagg

#endif
