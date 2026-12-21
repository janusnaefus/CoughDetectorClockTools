CoughDetector / DustMonitor computer tools

Extract this whole ZIP to a writable folder on your computer. Open the folder
for the task you want:

  clock/                    Set either device's UTC clock.
  magnetic-csv/             Convert copied Cough magnetic BIN files to CSV.
  firmware/C_001/           Update the registered CoughDetector v1.1.
  firmware/D_001/           Update the registered DustMonitor v1.0.
  manuals/                 PDF, text and editable device guides.

The clock and converter work on Windows x64 and Linux x86_64. Open the EXE on
Windows; use the included shell launcher or Linux binary on Linux. Read each
folder's README first. Dust PM and SHT files already are CSV.

Before updating, stop recording, finish copying files and close the device's
file-browser window. Select the matching product folder and check its full UID.
Connect its USB, press and release BOOT, then open detector-update.exe or run
sh ./detector-update.sh. Keep USB connected until PASS. If several devices are
in ROM update mode, use the explicit --serial command in that folder's README.
The tool checks and installs the adjacent firmware, verifies flash readback
and the returned application identity, and preserves existing SD recordings.

Windows may need a one-time WinUSB driver installation for the exact STM32 ROM
device. Linux needs ordinary serial/USB access, glibc and libudev.so.1. The tools
do not install drivers or request administrator privileges automatically. Read
the device-specific instructions when permissions are missing.

manifest.json identifies the selected firmware, source revisions, versions,
qualification status and every supplied file. SHA256SUMS.txt covers the manifest
and payload. Sources, runtime sources and licence notices accompany each tool.
No Python or development checkout is needed to run the downloaded executables.
