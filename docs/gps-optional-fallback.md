# Optional GPS Fallback

## Purpose

Add optional UART GPS support for the Heltec WiFi LoRa 32 V3 tracker project without making missing GPS hardware a boot-time problem.

## GPS Source-Of-Truth Files Inspected

- `variants/esp32s3/heltec_v3/variant.h`
- `src/gps/GPS.h`
- `src/gps/GPS.cpp`
- `src/GPSStatus.h`
- `src/mesh/NodeDB.cpp`
- `src/mesh/MeshService.cpp`
- `src/modules/PositionModule.cpp`
- `protobufs/meshtastic/config.proto`
- `docs/heltec-v3-tracker-dev-setup.md`

These files establish:

- `heltec-v3` previously had no GPS pin mapping in the stock variant
- Meshtastic GPS creation uses board macros first, then `config.position.*_gpio`
- runtime GPS state already exists through `GPS`, `GPSStatus`, and `config.position.gps_mode`
- self-position updates flow from `GPSStatus` through `MeshService::onGPSChanged()` into `NodeDB`

## Actual Heltec V3 GPS Pin Mapping Added

For this tracker project, the Heltec V3 variant now defines:

- `GPS_RX_PIN = 48`
- `GPS_TX_PIN = 47`

This matches GT-U7 / NEO-6M-style UART wiring:

- GPS `TXD` -> board `GPIO 48`
- GPS `RXD` -> board `GPIO 47`

`PIN_GPS_EN` is intentionally not added in this prompt.

## Practical Wiring

Use the GPS module UART pins with crossed TX/RX wiring:

- GPS `TXD` -> Heltec V3 `GPIO 48`
- GPS `RXD` -> Heltec V3 `GPIO 47`
- GPS `GND` -> Heltec V3 `GND`
- GPS `VCC` -> Heltec V3 `3V3` for typical 3.3 V UART GPS modules

Notes:

- TX and RX must be crossed, not connected straight through.
- Confirm your GPS module power requirement before wiring `VCC`.
- This repo does not define a `PIN_GPS_EN` control line for Heltec V3, so GPS power is not switched by firmware in this setup.

## Chosen Optional-GPS Behavior

Chosen behavior:

- enable the existing Meshtastic GPS stack on Heltec V3 by adding the UART pin mapping
- reuse the existing GPS probe and status pipeline
- if probing exhausts all supported baud-rate attempts with no device response, treat GPS as absent for this boot and stop the active retry loop

This keeps GPS absence boring and safe:

- boot continues normally
- no tracker-specific GPS math is attempted
- no custom UI is required

## Tracker GPS State Model

The tracker-facing state model exposes:

- `hardware_off`: firmware GPS mode is not enabled
- `not_present`: GPS is configured absent, the GPS object is unavailable, or probing completed without finding a device on this boot
- `booting`: GPS is enabled and still initializing
- `searching`: GPS is enabled and active, but no fix is available yet
- `fix`: GPS has a valid fix
- `error`: GPS is enabled and initialized, but did not land in the expected searching or fix states

The tracker-facing snapshot also reports:

- whether the local node currently has a valid own position
- the local position time from `NodeInfoLite.position.time` when valid
- `GPSStatus.lastFixMillis`

## External Hardware Switch Limitation

This repository supports a physical GPS switch only when a board defines `PIN_GPS_SWITCH`.

Heltec V3 does not define `PIN_GPS_SWITCH` in this prompt, and there is no repo-verified firmware signal for the external switch state.

Therefore the firmware cannot directly know whether the user’s external GPS power switch is off.

Safest achievable interpretation in this prompt:

- if the switch is off and the GPS never answers on UART, probing is treated as `not_present` for this boot
- this is intentionally not treated as a fatal error
- if the switch is turned on later, reprobe requires a reboot or a future explicit control path

## Intentionally Not Implemented Yet

- bearing or distance calculations
- tracker target navigation
- full tracker menu integration
- compass or relative heading behavior
- Bluetooth transport-level pairing semantics
- firmware control of an external GPS power switch on Heltec V3

## Work Log

- 2026-03-13: Verified that stock `heltec-v3` had no GPS variant pins, while the Meshtastic GPS stack already supports optional probing and runtime enable or disable states.
- 2026-03-13: Added Heltec V3 UART GPS pins and a probe-exhausted fallback so absent GPS hardware is treated as safe for the current boot.
