#pragma once

// Hver funksjon har en setup_...() som er tom hvis funksjonen er slått av,
// slik at main.cpp slipper #ifdef.

namespace apagg {

void setup_display();   // FEATURE_OLED
void setup_ads();       // FEATURE_ADS
void setup_pump();      // FEATURE_PUMP_INPUTS, FEATURE_RPM
void setup_lamp();      // FEATURE_LAMP
void setup_dht();       // FEATURE_DHT
void setup_onewire();   // FEATURE_ONEWIRE
void setup_bme();       // FEATURE_BME

#ifdef FEATURE_OLED
// Viser to tekstlinjer på OLED-skjermen.
void display_text(const char* title, const char* value);
#endif

}  // namespace apagg
