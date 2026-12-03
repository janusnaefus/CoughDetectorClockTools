# CoughDetector firmware updater — H7-20261204

For the approved CoughDetector v1.1, MCU UID0023001E4731500120353351, only.
This is the H7 review firmware for carrier v1.1. Windows installation and
Linux programming/readback plus a separate running-build check have passed.
See VALIDATION.txt for the test conditions and remaining recovery limitation.

Extract the complete package into a local writable folder. Stop recording and
close file transfers. Connect the detector to USB, then press and release BOOT
once through its hole. Keep USB connected throughout the update.

On Windows, open detector-update.exe. On Linux x86_64, run
`sh ./detector-update.sh`. Press Enter when ready. The updater checks the exact
device, installs the adjacent firmware, reads it back, restarts the application
and verifies its running build. PASS appears after those checks and helper
closure. The clock tool is included as the version checker; it does not set UTC
during an update. The existing SD recordings and clock settings are retained.

`--check` verifies the package without accessing USB. `--update` starts without
the Enter prompt. If several DFU devices are connected, explicitly select this
detector with `--serial 0023001E4731500120353351`. A different UID, incorrect
image, missing helper, or mismatched hash is refused. This package cannot update
the Dust Monitor.

If programming or verification fails, the updater does not start an unverified
image. Leave USB connected, press/release BOOT and run the same complete package
again. The protected MCU ROM provides this recovery independently of the
application. Interruption during programming has been tested in host fixtures;
that interruption has not been deliberately induced on the physical detector. Logs and flash readbacks remain in a new update-evidence folder
beside the program. Do not remove that folder while an update is running.

Windows needs WinUSB for the STM32 ROM DFU device0483:DF11, serial2058336F4731.
An administrator may need to install that driver once. Use Zadig only for that
exact ROM device; do not replace the ordinary CoughDetector serial/MTP drivers,
Nano or debugger driver. The verified worker already has this driver. Routine
updates do not request administrator rights.

Linux needs access to that exact USB device, plus glibc, libudev.so.1 and their
normal system dependencies. If access is denied, ask the administrator to grant
the active user access through an exact-device udev/ACL rule. The program does
not run sudo or change USB permissions. No development checkout or Python is
required. Terminal colour is disabled for redirected output or NO_COLOR.

Source and release-specific pins are included. The separate dfu-util0.11
executables are GPLv2-or-later and include statically linked libusb under its
LGPL license. Both license texts, corresponding upstream sources and upstream
binary build notes are included. The Linux utility also uses the system libudev.
Build the updater C source with a C11 compiler and sha256.c, including the
generated detector_update_config.h. The clock source additionally uses Windows
SetupAPI/CfgMgr32/Advapi32. The package manifest records exact file hashes.
