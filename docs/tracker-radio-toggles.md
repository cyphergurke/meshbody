# Tracker Radio Toggles

## Purpose

Add narrow, tracker-local control for Bluetooth and WiFi without inventing a separate radio stack or broad config rewrite.

## Source-Of-Truth Files Inspected

- `protobufs/meshtastic/config.proto`
- `src/main.cpp`
- `src/mesh/NodeDB.cpp`
- `src/platform/esp32/main-esp32.cpp`
- `src/nimble/NimbleBluetooth.cpp`
- `src/mesh/wifi/WiFiAPClient.cpp`
- `src/modules/SystemCommandsModule.cpp`
- `src/graphics/draw/MenuHandler.cpp`

These files establish:

- Bluetooth persistence already lives in `config.bluetooth.enabled`
- WiFi persistence already lives in `config.network.wifi_enabled`
- `config.proto` documents `wifi_enabled` as `Enable WiFi (disables Bluetooth)`
- ESP32 Bluetooth disable can be applied immediately, but enabling again is reboot-sensitive
- the stock WiFi menu already applies changes by updating config and scheduling a reboot

## Chosen Control Model

### Bluetooth

- desired state persists in tracker settings and is copied into `config.bluetooth.enabled` during boot
- disabling Bluetooth on ESP32 is applied immediately through the existing `disableBluetooth()` path
- enabling Bluetooth is treated as deferred until reboot
- enabling Bluetooth forces tracker WiFi state off to stay consistent with the repo's WiFi/Bluetooth exclusivity

### WiFi

- desired state persists in tracker settings and is copied into `config.network.wifi_enabled` during boot
- WiFi changes are treated as deferred until reboot
- enabling WiFi forces tracker Bluetooth state off and disables runtime Bluetooth immediately when possible
- this matches the safer existing Meshtastic pattern used by the stock WiFi menu

## Tracker Wiring

- tracker-local persistence source: `src/tracker/TrackerSettings.h` and `src/tracker/TrackerSettings.cpp`
- tracker radio control source: `src/tracker/TrackerRadio.h` and `src/tracker/TrackerRadio.cpp`
- boot application path: `src/main.cpp`

Tracker settings remain the local source of intent, but the actual subsystem behavior continues to use the normal Meshtastic config fields and runtime helpers.

## UI Exposure

The tracker UI exposes radio control from the tracker select action:

- long press on tracker screens opens a small `Tracker Radio` overlay
- the overlay offers:
  - `Back`
  - Bluetooth toggle
  - WiFi toggle
- result banners are explicit about immediate apply, reboot-required apply, or unavailable hardware
- the tracker info screen shows `BT:on/off` and `WiFi:on/off`
- `*` on the info screen means a reboot is still required for a pending radio change

## Limitations

- this checkout's Heltec V3 variant still exposes only one button, so tracker radio control is limited to the existing single-button-safe overlay flow
- Bluetooth and WiFi are normalized as mutually exclusive because the checked repo config and stock menus treat WiFi as disabling Bluetooth
- there is no attempt here to promise a live runtime WiFi shutdown or restart path beyond the existing safe reboot-based behavior
- this prompt does not add Bluetooth transport pairing semantics or background radio orchestration

## Work Log

- 2026-03-13: Verified from `config.proto`, `MenuHandler`, `SystemCommandsModule`, and ESP32 Bluetooth code that Bluetooth and WiFi already use different risk profiles, so the tracker control path keeps Bluetooth-off immediate on ESP32 and keeps WiFi changes reboot-gated.
