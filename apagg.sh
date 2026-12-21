#!/usr/bin/env bash
# Bygg, last opp og overvåk SensESP-apagg fra kommandolinjen.
# Kjør ./apagg.sh uten argumenter for hjelp.

set -euo pipefail
cd "$(dirname "$0")"

ENVS=(lampe pumpe)
# Lokal innstilling (ikke i git): lag .apagg.env med f.eks. PORT=/dev/cu.usbserial-0001
if [ -z "${PORT:-}" ] && [ -f .apagg.env ]; then
  # shellcheck disable=SC1091
  . ./.apagg.env
fi
DEFAULT_ENV="${APAGG_ENV:-lampe}"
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
  ./apagg.sh flash
  ./apagg.sh ota lampe 192.168.1.50

Seriell port: er det flere enheter, får du velge fra en liste. Eller bruk:
  PORT=/dev/cu.usbserial-0001 ./apagg.sh upload   Velg seriell port selv

Valgfritt:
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

# Velg seriell port. Bruker PORT hvis den er satt. Ellers: én port brukes
# automatisk, og er det flere, får du velge fra en liste.
choose_port() {
  [ -n "${PORT:-}" ] && return 0

  local entries
  entries=$("$PIO" device list --serial --json-output 2>/dev/null | python3 -c '
import json, sys
try:
    devices = json.load(sys.stdin)
except Exception:
    devices = []
seen = {}
for d in devices:
    port = d.get("port", "")
    if any(x in port for x in ("Bluetooth", "debug-console", "wlan-debug")):
        continue
    hwid = d.get("hwid", "n/a")
    desc = d.get("description", "").replace("\t", " ")
    if hwid.startswith("USB VID:PID="):
        info = hwid[len("USB VID:PID="):]
    else:
        info = ""
    # Samme enhet kan ha flere portnavn (f.eks. usbserial-* og SLAB_USBtoUART).
    # Behold ett per enhet, og foretrekk usbserial-navnet.
    key = hwid if hwid != "n/a" else port
    if key not in seen or ("usbserial" in port and "usbserial" not in seen[key][0]):
        seen[key] = (port, (desc + "  " + info).strip())
for port, text in seen.values():
    print(port + "\t" + text)
' 2>/dev/null || true)

  if [ -z "$entries" ]; then
    echo "Fant ingen seriell enhet. Sjekk kabelen, eller bruk PORT=/dev/... ./apagg.sh ..."
    return 1
  fi

  local ports=() descs=() port desc
  while IFS=$'\t' read -r port desc; do
    ports+=("$port"); descs+=("$desc")
  done <<< "$entries"

  if [ "${#ports[@]}" -eq 1 ]; then
    PORT="${ports[0]}"
    echo ">> Bruker $PORT (${descs[0]})"
    return 0
  fi

  if [ ! -t 0 ]; then
    echo "Flere serielle enheter funnet. Velg med PORT=/dev/... ./apagg.sh ..."
    printf '  %s\n' "${ports[@]}"
    return 1
  fi

  echo "Flere serielle enheter funnet:"
  local i
  for i in "${!ports[@]}"; do
    printf '  %d) %s  %s\n' "$((i + 1))" "${ports[$i]}" "${descs[$i]}"
  done
  local choice
  read -r -p "Velg enhet [1-${#ports[@]}]: " choice
  if ! [[ "$choice" =~ ^[0-9]+$ ]] || [ "$choice" -lt 1 ] || [ "$choice" -gt "${#ports[@]}" ]; then
    echo "Ugyldig valg."
    return 1
  fi
  PORT="${ports[$((choice - 1))]}"
  echo ">> Bruker $PORT"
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
    ensure_pio; pick_env "$@"; choose_port
    # shellcheck disable=SC2046
    "$PIO" run -e "$ENV" -t upload $(port_args) ;;
  flash)
    ensure_pio; pick_env "$@"; choose_port
    # shellcheck disable=SC2046
    "$PIO" run -e "$ENV" -t upload $(port_args)
    if [ -n "${PORT:-}" ]; then
      "$PIO" device monitor --port "$PORT"
    else
      "$PIO" device monitor
    fi ;;
  monitor)
    ensure_pio; choose_port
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
