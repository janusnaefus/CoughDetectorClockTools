# CoughDetector and DustMonitor computer tools

Download the [Windows/Linux tools and device firmware ZIP](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/tools-v0.4.0/detector-tools-20261219.zip)
and extract the whole package to a local folder. It includes the shared clock
setter, magnetic CSV converter, device-specific updaters, guides and source.

| Task | Package folder | Instructions |
|---|---|---|
| Set either device's UTC clock | `clock/` | Steps below |
| Convert copied Cough magnetic BIN files to CSV | `magnetic-csv/` | [CSV guide](magnetic-csv/README.md) |
| Update C_001 or D_001 | Matching folder under `firmware/` | Read that folder's README and check the full MCU UID |
| Use CoughDetector | `manuals/` | [PDF](manual/CoughDetector-guide.pdf), [text](manual/CoughDetector-guide.txt) |
| Use DustMonitor | `manuals/` | [PDF](manual/DustMonitor-guide.pdf), [text](manual/DustMonitor-guide.txt) |

Each firmware updater is bound to its stated product and full MCU UID. Another
unit needs its own matching package. Dust PM and SHT recordings already are CSV.

## Set the detector's clock

Connecting USB alone does not set the clock. Use `clock/` in the extracted package.

1. Extract the whole package to a folder on your computer.
2. Finish recording and file transfers, close the detector's file-browser window, and connect USB.
3. In `clock/`, open `detector-clock.exe` on Windows 10/11 or run `sh ./detector-clock.sh` on Linux x86_64.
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
