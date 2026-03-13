# Heltec V3 Development Setup

## Purpose

Set up a clean, fork-ready Meshtastic firmware workspace for Heltec WiFi LoRa 32 V3 on Linux with VSCode and PlatformIO, without changing Meshtastic runtime behavior.

## Prerequisites

- Linux with USB serial access.
- Git.
- VSCode.
- VSCode PlatformIO extension: `platformio.platformio-ide`.
- A GitHub fork of `meshtastic/firmware` for normal day-to-day development.
- A USB data cable.

Repo-verified notes:

- The repository recommends the PlatformIO VSCode extension in `.vscode/extensions.json`.
- The main PlatformIO entrypoint is `platformio.ini`.
- The repository default branch in this checkout is `develop`.

## Repository Setup

Recommended fresh setup from your fork:

```bash
git clone git@github.com:<your-github-user>/firmware.git meshtastic-firmware
cd meshtastic-firmware
git remote add upstream https://github.com/meshtastic/firmware.git
git fetch upstream --tags
git switch develop
git branch --set-upstream-to=upstream/develop develop
git submodule update --init --recursive
code --install-extension platformio.platformio-ide
code .
git switch -c feature/heltec-v3-dev-setup
```

If you already cloned the official repo directly and want to convert this checkout into a fork-friendly layout:

```bash
git remote rename origin upstream
git remote add origin git@github.com:<your-github-user>/firmware.git
git fetch upstream --tags
git submodule update --init --recursive
git switch -c feature/heltec-v3-dev-setup
```

## Sync Fork With Upstream

```bash
git fetch upstream --tags
git switch develop
git rebase upstream/develop
git push origin develop
```

## Create a Feature Branch

```bash
git fetch upstream
git switch develop
git rebase upstream/develop
git switch -c feature/<short-feature-name>
```

Example:

```bash
git switch -c feature/heltec-v3-gps-integration
```

## Build Heltec V3

Exact repo-verified PlatformIO environment:

```bash
heltec-v3
```

Build command:

```bash
pio run -e heltec-v3
```

The build artifacts are expected under:

```bash
.pio/build/heltec-v3/
```

## Flash Heltec V3

Normal USB upload with PlatformIO:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyACM0
```

Alternative common device path:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyUSB0
```

Factory-style recovery flash using the repo script:

```bash
cd .pio/build/heltec-v3
../../../bin/device-install.sh -p /dev/ttyACM0 -f firmware-heltec-v3-*.factory.bin
```

## Serial Monitor

The ESP32-S3 base config sets `monitor_speed = 115200`.

Command:

```bash
pio device monitor -p /dev/ttyACM0 -b 115200
```

Alternative common device path:

```bash
pio device monitor -p /dev/ttyUSB0 -b 115200
```

## Common Linux USB and Permission Pitfalls

Check the exposed serial device:

```bash
ls -l /dev/ttyACM* /dev/ttyUSB*
```

Watch kernel messages while plugging in the board:

```bash
dmesg --follow
```

If serial access fails, add your user to the serial group and log out and back in:

Debian or Ubuntu:

```bash
sudo usermod -aG dialout "$USER"
```

Arch:

```bash
sudo usermod -aG uucp "$USER"
```

Fedora:

```bash
sudo usermod -aG dialout "$USER"
```

If upload still fails:

- Confirm the cable is a data cable.
- Close any serial monitor before upload.
- Check whether the board enumerates as `ttyACM*` or `ttyUSB*`.
- Retry after manually entering bootloader mode if auto-reset is unreliable.

## Validated Repo Findings

- PlatformIO entrypoint: `platformio.ini`
- Variant includes are loaded via `extra_configs` in `platformio.ini`
- Heltec WiFi LoRa 32 V3 env: `variants/esp32s3/heltec_v3/platformio.ini`
- Exact env name: `heltec-v3`
- Variant extends ESP32-S3 base: `variants/esp32s3/heltec_v3/platformio.ini`
- Board-specific Meshtastic pin and capability definitions: `variants/esp32s3/heltec_v3/variant.h`
- ESP32-S3 common monitor speed: `variants/esp32s3/esp32s3.ini`
- Common ESP32 upload defaults and filesystem config: `variants/esp32/esp32-common.ini`
- Firmware artifact naming comes from `bin/platformio-pre.py`
- Factory flash helper script is `bin/device-install.sh`
- This repo does not contain a custom `boards/heltec_wifi_lora_32_V3.json`; the board ID is referenced from PlatformIO in `variants/esp32s3/heltec_v3/platformio.ini`
- Contributor and repo guidance checked: `README.md`, `CONTRIBUTING.md`, `.github/copilot-instructions.md`

## Work Log

- 2026-03-13: Verified the Meshtastic PlatformIO entrypoints, the exact `heltec-v3` environment, the Heltec V3 variant files, and the repo flash helper script before documenting commands.
- 2026-03-13: Did not modify firmware behavior, board configs, or build scripts.
- 2026-03-13: Prompt 1 verified that the main persisted settings path is `NodeDB` under `/prefs/*.proto`, and that feature-private persisted data in this repo can also live in separate `/prefs` files when widening shared protobuf config would be disproportionately invasive.
- 2026-03-13: Prompt 3 verified that stock `heltec-v3` did not ship with GPS pins in its variant, and that optional GT-U7 support for this tracker fork uses board UART pins `GPIO 48/47` through the existing Meshtastic GPS stack.
- 2026-03-13: Prompt 5 verified that the checked Heltec V3 variant currently defines one user button (`BUTTON_PIN 0`) and no repo-local second-button input path.
