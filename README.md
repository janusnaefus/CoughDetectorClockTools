# CoughDetector and DustMonitor computer tools

Use the shared clock setter and device guides below. The magnetic CSV converter
is for CoughDetector recordings. Keep the installed hourly firmware unless the
maintainer selects a matching update package for your device.

Choose the tool for your task. Tool packages include Windows and Linux executables and source.

| Task | Download | Instructions |
|---|---|---|
| Set either device's UTC clock over USB | [Shared clock setter 0.3.0](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/v0.3.0/detector-clock-20261208.zip) | Steps below |
| Export copied magnetic BIN files to spreadsheet CSV | [Magnetic CSV converter 0.1.1](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/magnetic-csv-v0.1.1/detector-magnetic-csv-hourly-20261206.zip) | [CSV guide](magnetic-csv/README.md) |
| Use CoughDetector | [CoughDetector guide PDF](manual/CoughDetector-guide.pdf) | [Text guide](manual/CoughDetector-guide.txt) |
| Use DustMonitor | [DustMonitor guide PDF](manual/DustMonitor-guide.pdf) | [Text guide](manual/DustMonitor-guide.txt) |
| Restore older H7 firmware when requested | [H7 review firmware and updater](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/firmware-h7-20261204/CoughDetector-H7-20261204-updater.zip) | [Installation and recovery](firmware-updater/README.txt) |

Both guides describe the 8 December shared interface. The H7 updater is an older
fallback for CoughDetector v1.1; it replaces the current hourly firmware and
must not be used on DustMonitor. Follow a maintainer's specific recovery advice.

## Set the detector's clock

Connecting USB alone does not set the clock. Download and extract the clock package.

1. Extract the whole package to a folder on your computer.
2. Finish recording and file transfers, close the detector's file-browser window, and connect USB.
3. On Windows 10/11, open `detector-clock.exe`. On Linux x86_64, run `sh ./detector-clock.sh` in the extracted folder.
4. If multiple devices are connected, select one and check the displayed name and serial number.
5. Type `SET`, `set` or any mixed case, then check the final **PASS** and clock difference.
6. Press one key at **Press any key to continue**. File access returns automatically.

No Python or firmware development tools are required to use the downloaded programs.

## Requirements

The Windows executable is currently unsigned. Linux requires glibc 2.34 or newer and ordinary permission to access the detector's serial port. The tool waits for the returning device's permissions to settle. If access remains denied, it checks the actual device node's permissions and group. When group membership would resolve access, it prints an administrator command for that group and your username; ask your administrator to approve it, then fully log out and log in again. Otherwise it asks for a permissions/ACL/udev review. It never assumes `dialout`, changes permissions or runs `sudo` automatically. Do not run it from the detector's file-browser mount.

The tool identifies CoughDetector and DustMonitor clock firmware on USB identity 1209:0001. `--status` reads the clock; `--self-test` checks the local protocol implementation without accessing a device. `--serial` selects a device by its 24-digit MCU/USB serial number. Noninteractive runs require it when multiple devices are attached; they do not wait for a final key.

## Time and accuracy

The device stores UTC. The tool sets it from the computer's clock, then checks a fresh device reading. The reported offset interval describes that exchange; it does not measure long-term oscillator drift or guarantee synchronization with a camera. Check the computer's time before setting the device. The tool makes one setting attempt and reports errors rather than retrying silently.

## Source and build

[manual/CoughDetector-guide.md](manual/CoughDetector-guide.md) is the editable shared
master. [DustMonitor-sections.md](manual/DustMonitor-sections.md) contains only
Dust-specific section replacements or additions. Generate both searchable PDFs,
combined Dust Markdown and plain-text guides with:

```sh
python -m pip install -r manual/requirements.txt
python manual/build_guides.py
```

Do not edit generated PDF/text or DustMonitor-guide.md directly. Inspect rendered
PDF pages after layout changes. For the Cough firmware's committed card header,
run `python manual/build_manual.py --firmware-root /path/to/firmware`; ordinary
firmware builds do not need the generator. Dust's card guide uses the generated
DustMonitor-guide.txt.

Source is in `source/`. Compile `detector_clock.c` and `sha256.c`, with that directory on the include path. Linux uses a C11 compiler. A Windows GNU C build additionally links `setupapi`, `cfgmgr32` and `advapi32`. The shell launcher belongs beside the Linux executable.

The files in `source/` correspond to shared clock release 0.3.0. The updater source, release pins, dependency sources and licences are in `firmware-updater/`; its executable and firmware are in the downloadable package. See each release's checksums for exact file identity. The [host checks](tests/README.md) document the clock client regression suite.
