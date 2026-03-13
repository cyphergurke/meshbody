# Tracker UI Foundation

## Source-Of-Truth Files Inspected

- `variants/esp32s3/heltec_v3/variant.h`
- `src/input/InputBroker.h`
- `src/input/InputBroker.cpp`
- `src/input/ButtonThread.h`
- `src/input/ButtonThread.cpp`
- `src/graphics/Screen.h`
- `src/graphics/Screen.cpp`
- `src/graphics/draw/UIRenderer.h`
- `src/graphics/draw/UIRenderer.cpp`
- `src/graphics/draw/MenuHandler.h`
- `src/graphics/draw/MenuHandler.cpp`
- `src/graphics/SharedUIDisplay.h`
- `src/graphics/SharedUIDisplay.cpp`

These files establish that:

- `Screen` owns the normal OLED frame carousel and screen state transitions
- `InputBroker` wakes the display through the power FSM and drops the first input event if the screen was off
- `ButtonThread` emits short-press and long-press events into `InputBroker`
- Heltec V3 currently defines only `BUTTON_PIN`, not `ALT_BUTTON_PIN` or `CANCEL_BUTTON_PIN`
- the existing single-button OLED path is short press to move forward and long press to select

## Chosen Screen Model

The tracker UI foundation adds four tracker frames to the existing normal screen carousel when the device role is `TRACKER` or `TAK_TRACKER`:

- `TRACKER_HOME`
- `TRACKER_TARGET`
- `TRACKER_GPS`
- `TRACKER_INFO`

The renderer only consumes tracker-facing state that already exists:

- target state from `TrackerTarget`
- GPS state from `TrackerGPS`
- navigation state from `TrackerNavigation`

The rendering layer does not recompute GPS, pairing, or distance logic.

## Chosen Button Behavior

Repo-verified limitation for Heltec V3 in this checkout:

- only one physical button is defined in `variant.h`

Therefore the implemented tracker UI uses the safest existing input path:

- short press on the user button: next screen
- long press on the user button: tracker action hook
- back support remains whatever the wider Meshtastic input stack already exposes on boards that define a separate back input

For tracker frames, the current select action is intentionally narrow:

- open a small tracker-local radio overlay
- allow Bluetooth and WiFi toggles through the tracker radio control path
- keep the rest of tracker UI interaction on the existing single-button-safe flow

This provides a future UI integration point without adding a deep menu tree yet.

## Wake And Standby Behavior

This prompt reuses the existing Meshtastic display wake path instead of adding a tracker-specific standby subsystem.

In this implementation, standby means:

- the existing screen power management has turned the display off
- the first input event wakes the display only
- that first wake press does not trigger tracker screen navigation or action

This behavior already exists through `InputBroker::handleInputEvent()` and `Screen::isScreenOn()`.

## Current Limitations

- no second Heltec V3 button is defined in the checked variant, so there is no repo-verified `Button A` plus `Button B` split on this target
- no `A+B` back combo was added because the target board definition does not expose the required second button input
- the tracker select action is currently limited to a small radio control overlay, not a general tracker settings tree
- tracker frames are shown only when device role is `TRACKER` or `TAK_TRACKER`

## Intentionally Not Implemented Yet

- target selection UI
- custom tracker setup flow
- full menu navigation tree
- relative heading, compass arrow, or turn guidance
- broad tracker settings menus beyond the small local radio control overlay
- custom standby timer policy separate from the existing screen power management

## Work Log

- 2026-03-13: Verified that Heltec V3 currently exposes only one button in `variant.h`, so the tracker UI foundation must stay on the existing single-button-safe input path.
- 2026-03-13: Added four tracker frames to the existing `Screen` carousel and a minimal select-action hook without changing tracker math or mesh runtime behavior.
- 2026-03-13: Extended the tracker select action into a small radio control overlay and kept reboot-required radio states explicit on-screen to avoid implying immediate runtime changes where the checked repo does not support them safely.
