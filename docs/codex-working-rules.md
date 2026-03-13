# Codex Working Rules

## Project Goal

Extend Meshtastic firmware for Heltec WiFi LoRa 32 V3 tracker-oriented use cases while keeping upstream sync practical.

## Current Scope

Only development setup, build discovery, and build validation are in scope unless the active prompt explicitly expands scope.

## Working Rules

- Do not modify runtime behavior unless the active prompt explicitly requires it.
- Always inspect before editing.
- Verify env names, scripts, config keys, and file paths from the repository before using them.
- Always prefer minimal diffs.
- Preserve upstream mergeability.
- Never rename broad existing structures without explicit need.
- Do not introduce speculative abstractions.
- Do not perform speculative refactors.
- Keep code, comments, and docs in English.
- Do not use `any` in TypeScript.
- When adding docs, keep them concise and operational.
- When making changes, append a short work log section to the relevant docs.
- If blocked, report the exact blocker and the checked files or commands.
- Before future feature work, identify the exact files to touch and why.
- Prefer official repository workflows over custom local inventions.
- Prefer the existing PlatformIO workflow and existing build scripts.
- Keep project-local docs factual and tied to checked repository files.

## Prompt Discipline

- Inspect the relevant build, variant, and script files first.
- Change only what is required for the active prompt.
- Avoid hidden assumptions about hardware capabilities.
- For board-specific work, confirm the active variant and build environment before editing source.
- For documentation updates, record non-obvious repo findings so later prompts do not need to rediscover them.

## Current Repo-Specific Findings

- Main PlatformIO entrypoint: `platformio.ini`
- Variant config loading is driven by `extra_configs` in `platformio.ini`
- Heltec WiFi LoRa 32 V3 env: `variants/esp32s3/heltec_v3/platformio.ini`
- Exact env name: `heltec-v3`
- Heltec V3 board-specific variant definitions: `variants/esp32s3/heltec_v3/variant.h`
- Upload and factory flashing helper: `bin/device-install.sh`
- This checkout currently points `origin` at the official upstream repository, not a personal fork.

## Work Log

- 2026-03-13: Created this file during Prompt 0 after verifying the PlatformIO entrypoints, Heltec V3 env, variant location, and repo flash helper script.
- 2026-03-13: No runtime code changes were made.
- 2026-03-13: Prompt 1 confirmed that core persisted settings live under `NodeDB` in `/prefs/*.proto`, and tracker-only groundwork should stay in a separate private `/prefs` file unless a prompt explicitly justifies widening shared protobuf schemas.
- 2026-03-13: Prompt 2 confirmed that known-node metadata is already exposed through `NodeDB` as `meshtastic_NodeInfoLite`, so tracker target resolution should read that existing state instead of adding a parallel node cache.
- 2026-03-13: Prompt 4 confirmed that tracker distance and geographic bearing can reuse the existing `NodeDB` position data and `GeoCoord` math helpers, so tracker navigation should stay a read-only derivation layer.
- 2026-03-13: Prompt 3 confirmed that Meshtastic already has an optional GPS stack with probing and `gps_mode`, and that Heltec V3 only needed board-specific UART pins plus a small no-device fallback for this tracker project.
- 2026-03-13: Prompt 5 confirmed that the checked Heltec V3 variant exposes only `BUTTON_PIN`, so tracker UI work on this target must stay compatible with the existing single-button screen flow unless board input definitions change.
- 2026-03-13: Prompt 6 and Prompt 7 confirmed that Meshtastic treats WiFi enablement as disabling Bluetooth, so tracker-local radio controls must normalize to that repo behavior and keep reboot-required states explicit in both UI and docs.
