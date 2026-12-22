// SensESP-apagg
//
// Pumpe-monitor og smart-lampe i ett prosjekt. Hvilke funksjoner som er med,
// styres av [env:...] i platformio.ini (se src/features.h og src/config.h).

#include "config.h"
#include "features.h"
#include "sensesp_app_builder.h"

using namespace sensesp;

reactesp::ReactESP app;

void setup() {
#ifndef SERIAL_DEBUG_DISABLED
  SetupSerialDebug(115200);
#endif

  apagg::setup_display();

  SensESPAppBuilder builder;
  sensesp_app = (&builder)
                    ->set_hostname(HOSTNAME)
                    // Valgfritt: fast WiFi og Signal K-server
                    //->set_wifi("SSID", "passord")
                    //->set_sk_server("192.168.10.3", 80)
                    ->enable_ota(OTA_PASSWORD)
                    ->get_app();

  apagg::setup_ads();
  apagg::setup_pump();
  apagg::setup_lamp();
  apagg::setup_dht();
  apagg::setup_onewire();
  apagg::setup_bme();

  sensesp_app->start();
}

void loop() { app.tick(); }
