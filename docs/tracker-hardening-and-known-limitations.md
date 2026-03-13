# Tracker Hardening And Known Limitations

## Tracker Source-Of-Truth Modules

- settings persistence: `src/tracker/TrackerSettings.h`, `src/tracker/TrackerSettings.cpp`
- target pairing-light state: `src/tracker/TrackerTarget.h`, `src/tracker/TrackerTarget.cpp`
- optional GPS fallback: `src/tracker/TrackerGPS.h`, `src/tracker/TrackerGPS.cpp`
- target navigation math: `src/tracker/TrackerNavigation.h`, `src/tracker/TrackerNavigation.cpp`
- radio control and status: `src/tracker/TrackerRadio.h`, `src/tracker/TrackerRadio.cpp`
- tracker screen rendering: `src/graphics/draw/TrackerRenderer.h`, `src/graphics/draw/TrackerRenderer.cpp`
- tracker screen integration and button routing: `src/graphics/Screen.h`, `src/graphics/Screen.cpp`
- boot-time settings application: `src/main.cpp`

Shared Meshtastic state still comes from existing core modules:

- node metadata and position: `src/mesh/NodeDB.h`, `src/mesh/NodeDB.cpp`
- GPS runtime: `src/gps/GPS.h`, `src/gps/GPS.cpp`, `src/GPSStatus.h`
- geo math: `src/gps/GeoCoord.h`, `src/gps/GeoCoord.cpp`
- Bluetooth and WiFi core behavior: `src/platform/esp32/main-esp32.cpp`, `src/nimble/NimbleBluetooth.cpp`, `src/mesh/wifi/WiFiAPClient.cpp`

## Normalized Tracker State Models

### Tracker target state

- `no_target_configured`
- `target_configured_not_seen`
- `target_seen_no_position`
- `target_ready`

### Tracker GPS state

- `hardware_off`
- `not_present`
- `booting`
- `searching`
- `fix`
- `error`

### Tracker navigation state

- `no_target_configured`
- `own_position_unavailable`
- `target_not_seen`
- `target_position_unavailable`
- `target_position_stale`
- `ready`

### Tracker radio apply state

- `applied_immediately`
- `deferred_until_reboot`
- `unavailable`
- `failed`

## Hardening Performed

- tracker settings now sanitize impossible radio combinations so persisted WiFi-on state clears tracker Bluetooth intent
- tracker settings save path writes a sanitized record even if older or incomplete in-memory state was present
- tracker radio boot application now normalizes the same WiFi-vs-Bluetooth exclusivity before copying settings into core config
- tracker radio status now reports hardware availability explicitly for UI rendering
- tracker renderer now uses navigation state on the tracker home screen so stale target data does not look ready
- tracker info screen now renders unavailable radios explicitly and marks pending reboot state with `* = reboot`
- the tracker radio overlay compile break was removed by deleting the stray invalid return path

## Known Limitations

- Heltec WiFi LoRa 32 V3 in this checkout still exposes only one button through `BUTTON_PIN`
- tracker UI therefore remains single-button-safe and does not implement a real `A`, `B`, and `A+B` control scheme
- Bluetooth enable on ESP32 is still reboot-gated because the checked repo Bluetooth stack does not provide a clean reversible runtime re-enable path
- WiFi changes remain reboot-gated because the stock Meshtastic menu already treats WiFi toggles that way
- tracker settings use a private `/prefs/tracker-settings.bin` file instead of widening shared protobuf config
- GPS external power-switch state is not directly observable on Heltec V3 in the checked repo, so switch-off is inferred only through missing UART device behavior
- tracker navigation remains read-only and intentionally does not provide heading, relative turn guidance, or map behavior

## Outside The Current Integration Plan

The following work is intentionally deferred:

- target selection UI flow
- richer tracker setup flow
- multi-target support
- compass, IMU, or relative orientation guidance
- deeper radio settings menus
- broad Meshtastic UI redesign

## Work Log

- 2026-03-13: Audited tracker modules and normalized the remaining tracker-local failure cases so missing settings, stale target position, absent GPS, and reboot-gated radio changes render explicitly instead of implying a ready state.
