#!/usr/bin/env bash
# Bygg, last opp og overvåk SensESP-apagg fra kommandolinjen.
# Kjør ./apagg.sh uten argumenter for hjelp.

set -euo pipefail
cd "$(dirname "$0")"

ENVS=(pumpe lampe)
DEFAULT_ENV="${APAGG_ENV:-pumpe}"
VENV=".venv"

usage() {
  cat <<EOF
Bruk: ./apagg.sh <kommando> [oppsett] [flere argumenter]

Kommandoer:
  build   [oppsett]            Bygg
  upload  [oppsett]            Bygg og last opp via USB
  flash   [oppsett]            Bygg, last opp via USB og åpne serial monitor
  monitor                      Åpne serial monitor
  ota     [oppsett] <ip>       Bygg og last opp over WiFi (OTA)
  clean   [oppsett]            Fjern byggefiler
  ports                        Vis tilkoblede serielle porter
  setup                        Installer PlatformIO (gjøres automatisk ved behov)

Oppsett: ${ENVS[*]}  (standard: $DEFAULT_ENV, kan endres med APAGG_ENV)

Eksempler:
  ./apagg.sh build lampe
  ./apagg.sh flash pumpe
  ./apagg.sh ota lampe 192.168.1.50

Valgfritt:
  PORT=/dev/cu.usbserial-0001 ./apagg.sh upload   Velg seriell port
  OTA_PASSWORD=hemmelig ./apagg.sh ota lampe IP   OTA-passord (standard: OTAord)
EOF
}

# Finn pio: først i PATH, ellers i lokal .venv. Installerer ved behov.
ensure_pio() {
  if command -v pio >/dev/null 2>&1; then
    PIO=pio
    return
  fi
  if [ ! -x "$VENV/bin/pio" ]; then
    echo ">> PlatformIO er ikke installert. Installerer i $VENV ..."
    command -v python3 >/dev/null 2>&1 || { echo "python3 mangler. Installer Python 3 først."; exit 1; }
    python3 -m venv "$VENV"
    "$VENV/bin/pip" install --quiet --upgrade pip platformio
  fi
  PIO="$VENV/bin/pio"
}

# Sjekk at oppsettet finnes
check_env() {
  for e in "${ENVS[@]}"; do
    [ "$1" = "$e" ] && return
  done
  echo "Ukjent oppsett: $1 (gyldige: ${ENVS[*]})"
  exit 1
}

# Hvis første argument er et oppsett, bruk det. Ellers standard.
pick_env() {
  if [ $# -gt 0 ] && [[ " ${ENVS[*]} " == *" $1 "* ]]; then
    ENV="$1"; SHIFT=1
  else
    # Et argument som ikke er et oppsett er en feil (unntatt for ota, der det er IP-adressen)
    if [ $# -gt 0 ] && [ "$cmd" != "ota" ]; then
      echo "Ukjent oppsett: $1 (gyldige: ${ENVS[*]})"; exit 1
    fi
    ENV="$DEFAULT_ENV"; SHIFT=0
  fi
  check_env "$ENV"
}

port_args() {
  if [ -n "${PORT:-}" ]; then
    echo "--upload-port $PORT"
  fi
}

cmd="${1:-}"
[ -n "$cmd" ] || { usage; exit 0; }
shift || true

case "$cmd" in
  help|-h|--help)
    usage ;;
  setup)
    ensure_pio
    "$PIO" --version ;;
  ports)
    ensure_pio
    "$PIO" device list ;;
  build)
    ensure_pio; pick_env "$@"
    "$PIO" run -e "$ENV" ;;
  upload)
    ensure_pio; pick_env "$@"
    # shellcheck disable=SC2046
    "$PIO" run -e "$ENV" -t upload $(port_args) ;;
  flash)
    ensure_pio; pick_env "$@"
    # shellcheck disable=SC2046
    "$PIO" run -e "$ENV" -t upload $(port_args)
    if [ -n "${PORT:-}" ]; then
      "$PIO" device monitor --port "$PORT"
    else
      "$PIO" device monitor
    fi ;;
  monitor)
    ensure_pio
    if [ -n "${PORT:-}" ]; then
      "$PIO" device monitor --port "$PORT"
    else
      "$PIO" device monitor
    fi ;;
  ota)
    ensure_pio; pick_env "$@"; shift "$SHIFT"
    [ $# -ge 1 ] || { echo "Mangler IP-adresse. Eksempel: ./apagg.sh ota $ENV 192.168.1.50"; exit 1; }
    export OTA_PASSWORD="${OTA_PASSWORD:-OTAord}"
    "$PIO" run -e "$ENV-ota" -t upload --upload-port "$1" ;;
  clean)
    ensure_pio; pick_env "$@"
    "$PIO" run -e "$ENV" -t clean ;;
  *)
    echo "Ukjent kommando: $cmd"; echo; usage; exit 1 ;;
esac
