# Heltec V3 Tracker Development Setup

This setup is for extending the official Meshtastic firmware for the Heltec WiFi LoRa 32 V3 using the repository's PlatformIO workflow.

## Prerequisites

- Linux with USB serial access.
- Git.
- Visual Studio Code.
- VSCode extension `platformio.platformio-ide`.
- A GitHub fork of `meshtastic/firmware` for long-term custom development.
- A USB data cable that exposes the board as `/dev/ttyACM*` or `/dev/ttyUSB*`.

Notes:

- The repository default branch is `develop`.
- The Heltec WiFi LoRa 32 V3 target environment in this repository is `heltec-v3`.
- This board variant is an ESP32-S3 target with SX1262 and SSD1306 OLED.

## Recommended Git Remote Model

Use a personal fork first.

Reason:

- `origin` stays pointed at your fork, so your feature branches and backups go to your namespace.
- `upstream` stays pointed at the official Meshtastic repository, so rebasing and syncing remain clean.
- This is the least disruptive model if you later carry local tracker-specific changes for a long time.

## Setup Steps

1. Fork `https://github.com/meshtastic/firmware` into your GitHub account.
2. Clone your fork, not upstream, so `origin` already points at your writable remote.
3. Add the official Meshtastic repository as `upstream`.
4. Initialize submodules.
5. Install the VSCode PlatformIO extension if it is not already installed.
6. Open the repository in VSCode and allow PlatformIO to install its core and toolchains.
7. Create a dedicated feature branch for Heltec V3 tracker work.

## Exact Shell Commands

Clone your fork and wire up remotes:

```bash
git clone git@github.com:<your-github-user>/firmware.git meshtastic-firmware
cd meshtastic-firmware
git remote add upstream https://github.com/meshtastic/firmware.git
git fetch upstream --tags
git switch develop
git branch --set-upstream-to=upstream/develop develop
git submodule update --init --recursive
```

Install the recommended VSCode extension and open the workspace:

```bash
code --install-extension platformio.platformio-ide
code .
```

Create the initial customization branch:

```bash
git switch -c feature/heltec-v3-tracker-base
```

## Build Steps

Build the official Heltec WiFi LoRa 32 V3 target:

```bash
pio run -e heltec-v3
```

Expected build output is under:

```bash
.pio/build/heltec-v3/
```

Important generated files include:

- `firmware-heltec-v3-<version>.bin`
- `firmware-heltec-v3-<version>.factory.bin`
- `firmware-heltec-v3-<version>.mt.json`
- `littlefs-heltec-v3-<version>.bin`
- `mt-esp32s3-ota.bin`

## Flash Steps

For normal development iterations, use PlatformIO upload over USB serial:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyACM0
```

If your board enumerates as `ttyUSB0` instead, use:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyUSB0
```

For a first full install or recovery flash using the repository script, run it from the build output directory so the script can find the companion metadata, OTA, and LittleFS images:

```bash
cd .pio/build/heltec-v3
../../../bin/device-install.sh -p /dev/ttyACM0 -f firmware-heltec-v3-*.factory.bin
```

## How To Create a New Feature Branch

Start new work from a clean, synced `develop`:

```bash
git fetch upstream
git switch develop
git rebase upstream/develop
git switch -c feature/<short-feature-name>
```

Example:

```bash
git switch -c feature/heltec-v3-gps-probe
```

## Common Linux USB Permission Issues

Check which serial device appeared:

```bash
ls -l /dev/ttyACM* /dev/ttyUSB*
```

Watch kernel messages while plugging in the board:

```bash
dmesg --follow
```

If PlatformIO or esptool cannot open the serial port, add your user to the common serial-access group and then log out and back in:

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

If the port still does not appear:

- Confirm the cable is a data cable, not charge-only.
- Disconnect other serial devices that may confuse port selection.
- Close any stale serial monitor before uploading.
- Retry with the board in bootloader mode if automatic reset fails.

## Scope Note

This setup keeps Meshtastic behavior unchanged.

- No tracker-specific logic is added here.
- No GPS changes are applied here.
- For this board, stock `heltec-v3` does not define GPS hardware pins in its variant, so optional GPS support should be handled in a later milestone with a deliberate board-extension approach.
