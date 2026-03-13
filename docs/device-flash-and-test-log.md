# Device Flash And Test Log

## Scope

Validate a connected Heltec WiFi LoRa 32 V3 on Linux, identify its serial device, collect pre-flash diagnostics, build the current firmware from this repository, flash it, and capture post-flash validation.

Date: 2026-03-13

## Repo Files Inspected

- `docs/codex-working-rules.md`
- `docs/heltec-v3-dev-setup.md`
- `docs/heltec-v3-tracker-dev-setup.md`
- `docs/tracker-hardening-and-known-limitations.md`
- `docs/tracker-radio-toggles.md`
- `docs/tracker-settings-foundation.md`
- `docs/tracker-ui-foundation.md`
- `platformio.ini`
- `variants/esp32s3/heltec_v3/platformio.ini`
- `variants/esp32s3/esp32s3.ini`
- `variants/esp32/esp32-common.ini`
- `bin/device-install.sh`

## PlatformIO Target

- Exact env: `heltec-v3`
- Variant file: `variants/esp32s3/heltec_v3/platformio.ini`
- Board ID: `heltec_wifi_lora_32_V3`
- Monitor speed: `115200`

## Source-Of-Truth Commands

Build:

```bash
pio run -e heltec-v3
```

Normal USB upload:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyACM0
```

Recovery flash helper from build directory:

```bash
cd .pio/build/heltec-v3
../../../bin/device-install.sh -p /dev/ttyACM0 -f firmware-heltec-v3-*.factory.bin
```

Serial monitor:

```bash
pio device monitor -p /dev/ttyACM0 -b 115200
```

## Linux Device Detection

Commands run:

```bash
ls -l /dev/ttyACM* /dev/ttyUSB* 2>/dev/null || true
python3 -m serial.tools.list_ports -v 2>/dev/null || true
lsusb
journalctl -k -n 120 --no-pager 2>/dev/null || true
journalctl -k --since '30 minutes ago' --no-pager | rg -i 'usb|tty|cdc|acm|cp210|ch34|esp32|espressif|silicon labs|qheng|wch'
ls -l /dev/serial/by-id /dev/serial/by-path 2>/dev/null || true
udevadm info --export-db | rg -n 'tty(ACM|USB)|CP210|CH34|Espressif|Heltec|Silicon Labs|QinHeng|wch|303a|10c4:ea60|1a86:7523'
```

Observed results:

- `ls -l /dev/ttyACM* /dev/ttyUSB* 2>/dev/null || true`
  - exact output: none
- `python3 -m serial.tools.list_ports -v`
  - exact relevant output:

```text
/dev/ttyS0
/dev/ttyS1
/dev/ttyS2
...
/dev/ttyS31
```

  - no `/dev/ttyACM*`
  - no `/dev/ttyUSB*`
- `lsusb`
  - exact output:

```text
Bus 001 Device 001: ID 1d6b:0002 Linux Foundation 2.0 root hub
Bus 001 Device 002: ID 0b05:1bef ASUSTek Computer, Inc. Bluetooth Controller
Bus 001 Device 004: ID 05e3:0608 Genesys Logic, Inc. Hub
Bus 001 Device 005: ID 048d:5702 Integrated Technology Express, Inc. RGB LED Controller
Bus 001 Device 006: ID 24ae:2002 Shenzhen Rapoo Technology Co., Ltd. RAPOO 5G Wireless Device
Bus 001 Device 007: ID 1532:0098 Razer USA, Ltd Razer DeathAdder Essential
Bus 001 Device 008: ID 045e:0719 Microsoft Corp. Xbox 360 Wireless Adapter
Bus 002 Device 001: ID 1d6b:0003 Linux Foundation 3.0 root hub
Bus 003 Device 001: ID 1d6b:0002 Linux Foundation 2.0 root hub
Bus 004 Device 001: ID 1d6b:0003 Linux Foundation 3.0 root hub
Bus 005 Device 001: ID 1d6b:0002 Linux Foundation 2.0 root hub
Bus 005 Device 002: ID 145f:0203 Trust Trust USB Camera
Bus 006 Device 001: ID 1d6b:0003 Linux Foundation 3.0 root hub
```

  - no obvious Heltec, Espressif, Silicon Labs CP210x, or WCH CH34x device present
- `dmesg | tail -n 120`
  - exact output:

```text
dmesg: read kernel buffer failed: Operation not permitted
```
- `journalctl -k -n 120 --no-pager`
  - accessible, but showed only unrelated Docker and bridge activity
  - no recent USB attach or serial-device enumeration for the board
- `/dev/serial/by-id` and `/dev/serial/by-path`
  - exact output: none
- `udevadm ... | rg ...`
  - exact output: none

Detected serial port:

- `/dev/ttyUSB0`

Assessment:

- The board now enumerates through a Silicon Labs CP2102 USB-UART bridge.
- The host session can see the device node, but cannot open it.
- This is a Linux serial permission blocker.

## Pre-Flash Boot Diagnostics

Attempted approach:

- Detect the USB serial device first.
- If detected, open a monitor at `115200` and capture boot logs.

Result:

- Could not open a serial monitor because `/dev/ttyUSB0` is not accessible to the current user.
- No pre-flash boot log was captured.
- No direct evidence about the existing Heltec firmware or the prior on-device `LoRa: Error` message could be collected from serial in this session.

## Build Result

Command run:

```bash
pio run -e heltec-v3
```

Result:

- Build succeeded.

Notable build output:

- Environment: `heltec-v3`
- Board: `heltec_wifi_lora_32_V3`
- Hardware: `ESP32S3 240MHz, 320KB RAM, 8MB Flash`
- RAM usage: `40.3% (132172 / 327680 bytes)`
- Flash usage: `62.9% (2101537 / 3342336 bytes)`

Observed build-time issue:

- During the `nanopb` step, Python reported:
  - `error: externally-managed-environment`
- Despite that message, PlatformIO completed the build successfully and reported:
  - `========================= [SUCCESS] Took 24.27 seconds =========================`

Generated artifacts in `.pio/build/heltec-v3/`:

- `firmware-heltec-v3-2.7.21.3fcbfe4.bin`
- `firmware-heltec-v3-2.7.21.3fcbfe4.factory.bin`
- `firmware-heltec-v3-2.7.21.3fcbfe4.elf`
- `firmware-heltec-v3-2.7.21.3fcbfe4.mt.json`
- `littlefs-heltec-v3-2.7.21.3fcbfe4.bin`
- `partitions.bin`

## Flash Result

Flash command attempted:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyUSB0
```

Result:

- Upload failed before flashing due to Linux serial permissions.

Exact uploader failure:

```text
Serial port /dev/ttyUSB0
A fatal error occurred: Could not open /dev/ttyUSB0, the port is busy or doesn't exist.
([Errno 13] could not open port /dev/ttyUSB0: [Errno 13] Permission denied: '/dev/ttyUSB0')
Hint: Try to add user into dialout or uucp group.
```

Planned normal flash command once the board enumerates:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyUSB0
```

Alternative if the board later enumerates as ACM:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyACM0
```

Recovery path already verified from repo sources:

```bash
cd .pio/build/heltec-v3
../../../bin/device-install.sh -p /dev/ttyUSB0 -f firmware-heltec-v3-*.factory.bin
```

## Post-Flash Validation

Not performed.

Reason:

- Flash did not start because the current user could not open `/dev/ttyUSB0`.

Planned validation command once flash succeeds:

```bash
pio device monitor -p /dev/ttyUSB0 -b 115200
```

## Real Blockers Encountered

- The Heltec board did not enumerate as `/dev/ttyACM*` or `/dev/ttyUSB*` during this session.
- The board later enumerated as `/dev/ttyUSB0` via `10c4:ea60` Silicon Labs CP2102.
- Direct `dmesg` access is blocked in this session: `Operation not permitted`.
- The current user is not in the `dialout` group.
- `/dev/ttyUSB0` is `crw-rw---- root dialout`, so monitor and upload fail with `Permission denied`.
- Because the port cannot be opened, pre-flash serial diagnostics, flashing, and post-flash validation could not be completed honestly.

## Next Recommended Action

1. Add the user to the Linux serial group:

```bash
sudo usermod -aG dialout "$USER"
```

2. Log out completely and log back in so the new group membership applies.
3. Confirm the refreshed session now includes `dialout`:

```bash
id
```

4. Re-test serial access:

```bash
pio device monitor -p /dev/ttyUSB0 -b 115200
```

5. If monitor access works, retry the normal PlatformIO upload:

```bash
pio run -e heltec-v3 -t upload --upload-port /dev/ttyUSB0
```

## Work Log

- 2026-03-13: Verified the exact `heltec-v3` PlatformIO env and traced its inheritance chain before running any build or upload command.
- 2026-03-13: Initial Linux USB and serial detection showed no enumerated Heltec serial device from this session.
- 2026-03-13: Built the current firmware successfully for `heltec-v3`.
- 2026-03-13: Confirmed later host enumeration as `ttyUSB0` on a CP2102 bridge from user-provided Linux output.
- 2026-03-13: Verified that monitor and upload both fail with `Permission denied` because the current user is not in `dialout`.
- 2026-03-13: Re-ran `pio run -e heltec-v3` successfully after the board was detected; artifacts remain current, but erase-and-reflash is still blocked until the user session has `dialout` access to `/dev/ttyUSB0`.
