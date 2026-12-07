# CoughDetector computer tools

Download the clock setter, firmware updater and guide for the H7 review. The clock tool has passed Windows and ordinary-user Ubuntu checks. The updater installs the selected H7 firmware on the specified CoughDetector v1.1; its [validation notes](firmware-updater/VALIDATION.txt) describe the Windows pass, Linux flash/readback and separate identity check, and untested interruption recovery. The [previous clock release](https://github.com/janusnaefus/CoughDetectorClockTools/releases/tag/v0.1.1) remains available.

Choose the tool for your task. Tool packages include Windows and Linux executables and source.

| Task | Download | Instructions |
|---|---|---|
| Set the detector's UTC clock over USB | [Clock setter 0.2.0](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/v0.2.0/detector-clock-20261203.zip) | Steps below |
| Export copied magnetic BIN files to spreadsheet CSV | [Magnetic CSV converter 0.1.1](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/magnetic-csv-v0.1.1/detector-magnetic-csv-hourly-20261206.zip) | [CSV guide](magnetic-csv/README.md) |
| Use the detector, charge it and read its recordings | [Detector guide PDF](manual/CoughDetector-guide.pdf) | [Matching text guide](manual/CoughDetector-guide.txt) |
| Install the H7 firmware on CoughDetector v1.1 | [H7 review firmware and updater](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/firmware-h7-20261204/CoughDetector-H7-20261204-updater.zip) | [Installation and recovery](firmware-updater/README.txt) |

The detector guide is revision 2026-12-04 H7 candidate for carrier v1.1. At your first review, try the clock setter on Windows/Linux as applicable, the magnetic CSV converter on one copied recording, and the firmware updater.

## Set the detector's clock

Connecting USB alone does not set the clock. Download and extract the clock package.

1. Extract the whole package to a folder on your computer.
2. Finish recording and file transfers, close the detector's file-browser window, and connect USB.
3. On Windows 10/11, open `detector-clock.exe`. On Linux x86_64, run `sh ./detector-clock.sh` in the extracted folder.
4. Type `SET`, `set` or any mixed case, then check the final **PASS** and clock difference.
5. Continue browsing recordings. A successful run on H7 firmware retains file access without cable reconnection.

No Python or firmware development tools are required to use the downloaded programs.

## Requirements

The Windows executable is currently unsigned. Linux requires glibc 2.34 or newer and ordinary permission to access the detector's serial port. The H7 tool waits for the returning device's permissions to settle. If access remains denied, it checks the actual device node's permissions and group. When group membership would resolve access, it prints an administrator command for that group and your username; ask your administrator to approve it, then fully log out and log in again. Otherwise it asks for a permissions/ACL/udev review. It never assumes `dialout`, changes permissions or runs `sudo` automatically. Do not run it from the detector's file-browser mount.

The tool supports the CoughDetector clock protocol on USB identity 1209:0001. `--status` reads the clock; `--self-test` checks the local protocol implementation without accessing a device. For unusual multi-device setups, `--serial` accepts the detector's USB serial number (its MCU identifier).

## Time and accuracy

The device stores UTC. The tool sets it from the computer's clock, then checks a fresh device reading. The reported offset interval describes that exchange; it does not measure long-term oscillator drift or guarantee synchronization with a camera. Check the computer's time before setting the device. The tool makes one setting attempt and reports errors rather than retrying silently.

## Source and build

Edit [manual/CoughDetector-guide.md](manual/CoughDetector-guide.md), the single guide source. To regenerate the searchable PDF and plain text:

```sh
python -m pip install -r manual/requirements.txt
python manual/build_manual.py
```

The generator preserves nested lists and download links. Do not edit the generated PDF or text. Maintainers with the firmware checkout can also pass `--firmware-root /path/to/firmware` to regenerate its on-card text and C header. Firmware builds use the committed header; they do not need the manual generator or this checkout.

Source is in `source/`. Compile `detector_clock.c` and `sha256.c`, with that directory on the include path. Linux uses a C11 compiler. A Windows GNU C build additionally links `setupapi`, `cfgmgr32` and `advapi32`. The shell launcher belongs beside the Linux executable.

The files in `source/` correspond to clock release 0.2.0. The updater source, release pins, dependency sources and licences are in `firmware-updater/`; its executable and firmware are in the downloadable package. See each release's checksums for exact file identity. The magnetic CSV converter's user trial remains pending.
