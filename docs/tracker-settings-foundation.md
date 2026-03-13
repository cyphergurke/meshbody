# Tracker Settings Foundation

## Why Tracker Settings Exist

Tracker-specific settings need a persistent home before later prompts add setup flows, pairing, target selection, or tracker UI behavior.

This prompt adds only the storage foundation. It does not change visible tracker behavior.

## Chosen Persistence Approach

Chosen approach: a private, versioned tracker settings file at `/prefs/tracker-settings.bin`.

Why this approach:

- The main Meshtastic device settings are persisted through `NodeDB` into shared protobuf-backed files under `/prefs`.
- Extending the shared `LocalConfig` or `LocalModuleConfig` schema would require broader protobuf and generated-code changes, including the `protobufs` submodule, for a groundwork-only change.
- The repository already has isolated persisted feature data outside the main top-level config files when a setting is feature-private, for example dedicated files under `/prefs`.
- A small private file keeps the patch narrow, explicit, and upstream-mergeable while still using the repo's existing filesystem and safe-write patterns.

## Exact Files Involved

- `src/tracker/TrackerSettings.h`
- `src/tracker/TrackerSettings.cpp`
- `src/main.cpp`
- `src/mesh/NodeDB.h`
- `src/mesh/NodeDB.cpp`
- `src/SafeFile.h`
- `src/SafeFile.cpp`
- `src/FSCommon.h`
- `src/mesh/TransmitHistory.cpp`
- `protobufs/meshtastic/localonly.proto`
- `protobufs/meshtastic/config.proto`

The first three files are the implementation for this prompt.

The remaining files were inspected as source-of-truth for the existing persistence style.

## Field List And Defaults

The tracker settings data model contains:

- `nickname`: empty string by default
- `short_name`: empty string by default
- `target_node_id`: `0` by default
- `target_display_name`: empty string by default
- `bluetooth_enabled`: defaults to the current persisted Meshtastic Bluetooth setting from `config.bluetooth.enabled`
- `wifi_enabled`: defaults to the current persisted Meshtastic Wi-Fi setting from `config.network.wifi_enabled`
- `setup_completed`: `false` by default
- `settings_version`: `1` by default

String field sizes intentionally align with existing Meshtastic user-name storage widths:

- long-name-like fields: 40 chars
- short-name-like field: 5 chars

## Compatibility And Migration Notes

- If the tracker settings file is missing, defaults are installed in memory and boot continues normally.
- If the file exists but is truncated, has a bad magic value, or has an unsupported version, defaults are installed in memory and boot continues normally.
- This prompt adds save support, but does not yet wire any UI or admin action to save settings.
- The file lives under `/prefs`, so a device factory reset that clears `/prefs` also clears tracker settings.
- `settings_version` is explicitly stored so future prompts can add deliberate migration logic without widening this prompt's scope.

## Intentionally Not Implemented Yet

- GPS integration
- target selection flow
- pairing flow
- bearing or distance calculations
- tracker-specific menu entries
- applying tracker settings to runtime Bluetooth or Wi-Fi behavior
- remote admin or protobuf API exposure for tracker settings

## Work Log

- 2026-03-13: Inspected `NodeDB`, shared local config protobufs, and isolated feature-specific persistence patterns before choosing the tracker settings storage path.
- 2026-03-13: Implemented a private, versioned `/prefs/tracker-settings.bin` foundation without changing visible tracker behavior.
- 2026-03-13: Prompt 2 added internal target set and clear helpers on top of the existing tracker settings file so future UI code can persist a single target without changing shared Meshtastic config schemas.
