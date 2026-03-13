#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
ENV_NAME="heltec-v3"
DEFAULT_PORT="/dev/ttyUSB0"
PORT="${DEFAULT_PORT}"
SKIP_BUILD=false
PIO_CMD=()
ESPTOOL_TOOL_DIR=""

resolve_pio() {
    if command -v pio >/dev/null 2>&1; then
        PIO_CMD=("$(command -v pio)")
        return 0
    fi

    if command -v platformio >/dev/null 2>&1; then
        PIO_CMD=("$(command -v platformio)")
        return 0
    fi

    if [[ -n "${SUDO_USER:-}" ]]; then
        local sudo_home
        local site_packages
        sudo_home="$(getent passwd "${SUDO_USER}" | cut -d: -f6)"

        site_packages="$(find "${sudo_home}/.local/lib" -maxdepth 2 -type d -path '*/site-packages' 2>/dev/null | sort | tail -n 1)"
        if [[ -n "${site_packages}" && -d "${site_packages}/platformio" ]]; then
            PIO_CMD=(sudo -u "${SUDO_USER}" env "PYTHONPATH=${site_packages}" /usr/bin/python3 -m platformio)
            return 0
        fi
    fi

    return 1
}

resolve_esptool_tool_dir() {
    local candidates=()

    if [[ -n "${SUDO_USER:-}" ]]; then
        local sudo_home
        sudo_home="$(getent passwd "${SUDO_USER}" | cut -d: -f6)"
        candidates+=("${sudo_home}/.platformio/packages/tool-esptoolpy")
    fi

    candidates+=("${HOME}/.platformio/packages/tool-esptoolpy")

    for candidate in "${candidates[@]}"; do
        if [[ -d "${candidate}" && -f "${candidate}/esptool.py" ]]; then
            ESPTOOL_TOOL_DIR="${candidate}"
            return 0
        fi
    done

    return 1
}

run_esptool() {
    PYTHONPATH="${ESPTOOL_TOOL_DIR}:${ESPTOOL_TOOL_DIR}/_contrib${PYTHONPATH:+:${PYTHONPATH}}" \
    /usr/bin/python3 -m esptool "$@"
}

show_help() {
    cat <<EOF
Usage: $(basename "$0") [-p PORT] [--skip-build]

Build and fully reflash a Heltec WiFi LoRa 32 V3 using the repo-verified
PlatformIO env and the existing factory install script.

Options:
  -p, --port PORT   Serial port to use. Default: ${DEFAULT_PORT}
  --skip-build      Reuse existing build artifacts instead of rebuilding.
  -h, --help        Show this help.

Examples:
  $(basename "$0")
  $(basename "$0") --port /dev/ttyACM0
  $(basename "$0") --skip-build
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -p|--port)
            PORT="${2:-}"
            shift 2
            ;;
        --skip-build)
            SKIP_BUILD=true
            shift
            ;;
        -h|--help)
            show_help
            exit 0
            ;;
        *)
            echo "Unknown argument: $1" >&2
            show_help >&2
            exit 1
            ;;
    esac
done

if [[ -z "${PORT}" ]]; then
    echo "Serial port must not be empty." >&2
    exit 1
fi

if [[ ! -e "${PORT}" ]]; then
    echo "Serial port not found: ${PORT}" >&2
    echo "Check ls -l /dev/ttyACM* /dev/ttyUSB*" >&2
    exit 1
fi

if [[ ! -r "${PORT}" || ! -w "${PORT}" ]]; then
    echo "Serial port is not accessible: ${PORT}" >&2
    ls -l "${PORT}" >&2 || true
    echo "Fix Linux serial permissions first, for example:" >&2
    echo "  sudo usermod -aG dialout \"\$USER\"" >&2
    echo "Then log out and back in, or run: newgrp dialout" >&2
    exit 1
fi

cd "${REPO_ROOT}"

if ! resolve_pio; then
    echo "PlatformIO executable not found." >&2
    echo "Install PlatformIO or run with a PATH that includes pio." >&2
    exit 1
fi

if ! resolve_esptool_tool_dir; then
    echo "PlatformIO esptool package not found." >&2
    echo "Expected tool-esptoolpy under ~/.platformio/packages/." >&2
    exit 1
fi

if [[ "${SKIP_BUILD}" != "true" ]]; then
    echo "Building ${ENV_NAME}..."
    "${PIO_CMD[@]}" run -e "${ENV_NAME}"
fi

BUILD_DIR="${REPO_ROOT}/.pio/build/${ENV_NAME}"
FACTORY_BIN="$(find "${BUILD_DIR}" -maxdepth 1 -type f -name 'firmware-heltec-v3-*.factory.bin' | sort | tail -n 1)"
LITTLEFS_BIN="$(find "${BUILD_DIR}" -maxdepth 1 -type f -name 'littlefs-heltec-v3-*.bin' | sort | tail -n 1)"
METAFILE="${FACTORY_BIN%.factory.bin}.mt.json"

if [[ -z "${FACTORY_BIN}" ]]; then
    echo "Factory firmware not found in ${BUILD_DIR}" >&2
    exit 1
fi

if [[ -z "${LITTLEFS_BIN}" ]]; then
    echo "LittleFS image not found in ${BUILD_DIR}" >&2
    exit 1
fi

echo "Using serial port: ${PORT}"
echo "Using factory image: $(basename "${FACTORY_BIN}")"
echo "About to erase and fully reflash the device."

cd "${BUILD_DIR}"

if [[ -f "mt-esp32s3-ota.bin" ]]; then
    PYTHON=/usr/bin/python3 \
    PYTHONPATH="${ESPTOOL_TOOL_DIR}:${ESPTOOL_TOOL_DIR}/_contrib${PYTHONPATH:+:${PYTHONPATH}}" \
    "${REPO_ROOT}/bin/device-install.sh" -p "${PORT}" -f "$(basename "${FACTORY_BIN}")"
else
    if [[ ! -f "${METAFILE}" ]]; then
        echo "Metadata file not found: ${METAFILE}" >&2
        exit 1
    fi

    SPIFFS_OFFSET="$(python3 - <<'PY' "${METAFILE}"
import json, sys
with open(sys.argv[1], "r", encoding="utf-8") as f:
    meta = json.load(f)
for part in meta.get("part", []):
    if part.get("subtype") == "spiffs":
        print(part["offset"])
        break
else:
    raise SystemExit("spiffs offset not found in metadata")
PY
)"

    echo "mt-esp32s3-ota.bin not present; using fallback flash path."
    echo "Erasing flash..."
    run_esptool --port "${PORT}" erase_flash
    echo "Flashing factory image at 0x0..."
    run_esptool --port "${PORT}" write_flash 0x0 "$(basename "${FACTORY_BIN}")"
    echo "Flashing LittleFS image at ${SPIFFS_OFFSET}..."
    run_esptool --port "${PORT}" write_flash "${SPIFFS_OFFSET}" "$(basename "${LITTLEFS_BIN}")"
fi

echo "Flash command finished."
echo "Recommended next step:"
printf '  '
printf '%q ' "${PIO_CMD[@]}"
printf 'device monitor -p %q -b 115200\n' "${PORT}"
