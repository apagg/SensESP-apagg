# SensESP-apagg

Pumpe-monitor og smart-lampe i ett SensESP-prosjekt for ESP32.

Samme kode brukes på flere ESP32-kort. Hvert kort har et eget oppsett (`[env:...]` i `platformio.ini`) som slår på de funksjonene det skal ha.

## Oppsett

| Env      | Funksjoner                                                      |
|----------|-----------------------------------------------------------------|
| `lampe`  | Hovedprogrammet (standard). WS2812B + PIR, DHT22, 1-Wire (4 følere), OLED, ADS1115 |
| `pumpe`  | Pumpe-monitor: ADS1115 (A0–A3), 2 digitale innganger, RPM-teller |

```
pio run -e pumpe              # bygg
pio run -e lampe -t upload    # bygg og last opp
```

## Bygge fra kommandolinjen

Scriptet `apagg.sh` pakker inn PlatformIO og installerer det selv i `.venv` hvis det mangler (krever Python 3).

```bash
./apagg.sh build                     # bygg lampe (standard)
./apagg.sh upload pumpe              # bygg pumpe og last opp via USB
./apagg.sh flash                     # last opp lampe og åpne serial monitor
./apagg.sh monitor                   # bare serial monitor
./apagg.sh ota lampe 192.168.1.50    # last opp over WiFi
./apagg.sh ports                     # vis serielle porter
```

Er det flere serielle enheter tilkoblet, får du velge fra en liste. Du kan også velge port selv med `PORT=/dev/cu.usbserial-0001 ./apagg.sh upload`. OTA-passord settes med `OTA_PASSWORD=...` (standard `OTAord`), og må være det samme som i firmwaren. Standardoppsett er `lampe`. Det kan endres med `APAGG_ENV=pumpe`.

## Pinner

| Funksjon               | Pinne  | Innstilling      |
|------------------------|--------|------------------|
| I2C (ADS1115, OLED)    | 21/22  | SDA/SCL          |
| Pumpe, digital inn 1   | 13     | `PUMP_IN1_PIN`   |
| Pumpe, digital inn 2   | 14     | `PUMP_IN2_PIN`   |
| RPM-teller             | 25     | `RPM_PIN`        |
| WS2812B                | 33     | `PIN_WS2812B`    |
| PIR                    | 13     | `PIR_PIN`        |
| DHT22                  | 5      | `DHT_PIN`        |
| 1-Wire                 | 4      | `ONEWIRE_PIN`    |

Pinnene kan endres med `-D NAVN=verdi` i `build_flags`. Pumpe og PIR bruker begge GPIO 13, så de kan ikke være på samme kort uten at en av dem flyttes.

## ADS1115

`ADS_CHANNELS` er en bitmaske som velger hvilke kanaler som brukes (`0x0F` = A0–A3, `0x03` = bare A0 og A1). Signal K-stien settes med `ADS_SK_PREFIX`, og skaleringen med `ADS_SCALE`.

## DHT22

Målinger som feiler (`NaN`) sendes aldri til Signal K, og verdier utenfor sensorens spesifikasjon (-40..80 °C, 0..100 % RH) forkastes. Etter 5 mislykkede målinger på rad forsøker koden å vekke sensoren. Hvis DHT22 får strøm fra en GPIO, kan den slås av og på: sett `-D DHT_POWER_PIN=26` i `build_flags` og koble sensorens VCC til den pinnen. Et 4,7–10 kΩ pull-up-motstand mellom datalinjen og 3,3 V anbefales.

## BME280 / BME680 / BMP280

Temperatur, fuktighet og lufttrykk fra en Bosch-sensor på I2C (samme buss som ADS1115 og OLED: SDA = 21, SCL = 22). Slått på i `lampe`. Brikketypen finnes automatisk ved å lese ID-registeret, så samme firmware passer til alle:

| Brikke | Verdier |
|--------|---------|
| BME280 | temperatur, fuktighet, trykk |
| BME680 | temperatur, fuktighet, trykk, gassmotstand |
| BMP280 | temperatur, trykk (ingen fuktighet) |

Adressen finnes automatisk (0x76, deretter 0x77), eller sett `-D BME_ADDR=0x77`. Signal K-stiene er `environment.lampe.name.bme.temperature` (Kelvin), `.relativeHumidity` (prosent), `.pressure` (Pascal) og `.gasResistance` (ohm, bare BME680). De kan endres i web-UI-et eller med `-D BME_SK_PREFIX=\"...\"`.

Ugyldige målinger sendes ikke. Hvis sensoren mangler eller faller ut, prøver koden på nytt hvert 30. sekund uten å stoppe resten av programmet. Gassmotstanden er et rått tall uten luftkvalitetsberegning (IAQ krever Boschs lukkede BSEC-bibliotek). BME680 blokkerer i ca. 0,2 sekunder per måling, og varmeelementet kan gi temperaturen noen tiendedeler for høy.

## OTA-passord

Standardpassordet er `OTAord`. Sett eget passord med `-D OTA_PASSWORD=\"...\"` i `build_flags`.

## Legge til en ny funksjon

1. Lag `src/ny.cpp` med en `setup_ny()`, og en tom variant for når funksjonen er av.
2. Legg `setup_ny()` i `src/features.h` og kall den i `main.cpp`.
3. Slå den på med `-D FEATURE_NY` i det oppsettet som skal ha den.
