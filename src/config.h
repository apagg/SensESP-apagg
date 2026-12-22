#pragma once

// Felles innstillinger. Funksjoner slås på med -D FEATURE_... i platformio.ini.
// Alt her kan overstyres med -D i build_flags.

#include <Arduino.h>

#ifndef HOSTNAME
#define HOSTNAME "SensESP-apagg"
#endif

#ifndef OTA_PASSWORD
#define OTA_PASSWORD "OTAord"
#endif

// ---- ADS1115 (I2C: SDA = 21, SCL = 22) ------------------------------------
// ADS_CHANNELS er en bitmaske: bit 0 = A0 ... bit 3 = A3 (0x0F = alle).
#ifndef ADS_CHANNELS
#define ADS_CHANNELS 0x0F
#endif
#ifndef ADS_SK_PREFIX
#define ADS_SK_PREFIX "electrical.ads"
#endif
#ifndef ADS_SCALE
#define ADS_SCALE 0.002065
#endif
// Stiene innstillingene lagres under (web-UI). Må være lik de gamle prosjektene
// for at lagrede innstillinger skal følge med ved oppdatering.
#ifndef ADS_CFG_LINEAR_PREFIX
#define ADS_CFG_LINEAR_PREFIX "/ads/"
#endif
#ifndef ADS_CFG_LINEAR_SUFFIX
#define ADS_CFG_LINEAR_SUFFIX "/linear"
#endif
#ifndef ADS_CFG_PATH_PREFIX
#define ADS_CFG_PATH_PREFIX "/ads/"
#endif
#ifndef ADS_CFG_PATH_SUFFIX
#define ADS_CFG_PATH_SUFFIX "/path"
#endif
#ifndef ADS_INTERVAL_MS
#define ADS_INTERVAL_MS 1000
#endif

// ---- Pumpe ---------------------------------------------------------------
#ifndef PUMP_IN1_PIN
#define PUMP_IN1_PIN 13
#endif
#ifndef PUMP_IN2_PIN
#define PUMP_IN2_PIN 14
#endif
#ifndef RPM_PIN
#define RPM_PIN 25
#endif

// ---- Lampe ---------------------------------------------------------------
#ifndef PIN_WS2812B
#define PIN_WS2812B 33
#endif
#ifndef NUM_PIXELS
#define NUM_PIXELS 60
#endif
#ifndef PIR_PIN
#define PIR_PIN 13
#endif

// ---- Klima ---------------------------------------------------------------
#ifndef DHT_PIN
#define DHT_PIN 5
#endif
// Valgfritt: GPIO som gir strøm til DHT22, så sensoren kan slås av og på hvis
// den låser seg. -1 = ikke i bruk (sensoren har fast strøm).
#ifndef DHT_POWER_PIN
#define DHT_POWER_PIN -1
#endif
#ifndef ONEWIRE_PIN
#define ONEWIRE_PIN 4
#endif

// ---- BME280 (I2C) --------------------------------------------------------
// 0 = automatisk (prøver 0x76, deretter 0x77). Ellers f.eks. -D BME_ADDR=0x77
#ifndef BME_ADDR
#define BME_ADDR 0
#endif
#ifndef BME_SK_PREFIX
#define BME_SK_PREFIX "environment.lampe.name.bme"
#endif
#ifndef BME_INTERVAL_MS
#define BME_INTERVAL_MS 5000
#endif
