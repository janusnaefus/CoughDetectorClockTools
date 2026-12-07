# CoughDetector guide

Revision 2026-12-07 hourly review candidate / carrier v1.1

Use the main button to start and stop recording. Connect USB to copy complete
recording folders or charge the batteries. Set the clock before a recording that
needs UTC timestamps.

## Downloads

- [Guide PDF](https://github.com/janusnaefus/CoughDetectorClockTools/raw/refs/heads/main/manual/CoughDetector-guide.pdf)
- [Clock setter for Windows and Linux](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/v0.2.0/detector-clock-20261203.zip)
- [Magnetic CSV converter](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/magnetic-csv-v0.1.1/detector-magnetic-csv-hourly-20261206.zip)
- [Older H7 fallback firmware and updater](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/firmware-h7-20261204/CoughDetector-H7-20261204-updater.zip)

Extract computer tools into a local folder before running them. Keep each
package together; do not run a program from the detector's file-browser mount.

## LEDs

The status LED is the single LED to the left of the main button.

- Green: ready on battery power.
- Blue: ready with USB power, from a computer or a charger.
- Yellow: busy booting, preparing or closing a recording, or accessing files.
- Pink: recording.
- Red while ON is held with USB connected: USB power disables the gesture.
- Solid red after a fault: retain `events.log` and `faults/` for support. The
  fault indication remains visible until the fault is cleared.
- A brief red warning can indicate an unset clock. Recording is still possible;
  set UTC before relying on calendar timestamps.

Ordinary ready/recording status darkens after about one minute on battery power;
recording continues. A short press wakes the display. USB power keeps it visible.

The five battery LEDs are to the right of the main button.

- Short press: approximate charge in 20% steps, left to right.
- Charging: completed steps stay white; the next step pulses white.
- All five green: the charge target is reached; ready for use.
- All five yellow: remaining charge is unknown; pulsing means charging.
- With USB power but no active charging, the available gauge stays visible.

## Buttons

The main ON button is between the status and battery LEDs.

- Hold for 5-6 seconds, then release, to turn on.
- Hold and release to turn off; an active recording closes first.
- A short press shows battery level for 2.4 seconds. A second short press within
  that window starts or stops recording.
- Normal ON gestures are disabled while USB power is connected. If you unplug
  USB while holding ON, release it before starting a new gesture.

BOOT is between the USB-C plug and SD-card slot, accessible with a pin through
the small hole. Use it for firmware updates.

If BOOT was pressed accidentally:

1. Disconnect the detector's USB-C cable and make sure BOOT is released.
2. Hold ON continuously until the device power-cycles and starts again, then
   release it. This is a very long hold, beyond the normal 5-6-second startup
   gesture.
3. Let startup finish before reconnecting USB.

If it remains unresponsive, release ON and use the USB recovery instructions in
the firmware updater package, or contact the maintainer.

## Charging

Connect a USB-C cable to a computer or a compatible USB power adapter.
Charging works while idle, including without a computer. It stops during
recording. Both battery-temperature inputs can inhibit charging.
Use a compatible 5 V / 3 A USB-C charger for the fastest charging. The
recorder selects its limit from the source advertisement; an ordinary
computer USB connection usually charges more slowly. The total battery
charging ceiling is about 3 A, shared between the two cells. Actual current
falls when the source, either cell or its temperature requires it.
All five green battery LEDs mean the configured charge target has been reached, not exactly
100% of the cells' rated capacity. The target avoids a prolonged final
top-up. A brief unplug/replug does not immediately discard a valid ready
indication; fresh battery measurements must still support it.

White pulses/second show measured amperes: 0.5 A gives one pulse every 2 s,
rounded to 1/12 pulse/s. A dim steady step means no displayable positive
current or no fresh reading; it is not a measured rate. Small current can
be normal near full charge or with limited input; zero can mean full or
inhibited. Monitor/charger failures use red error indication and logs.
If a low battery persistently fails to charge, check source/cable; retain
events.log and faults/ for support.

## Using the card

Stop recording before computer access; recording inhibits USB access and
charging. Copy whole folders; eject/unmount before unplugging. Turn off
before removing the card. Back up wanted data before deletion. The device
maintains recovery.bin. Deleting events.log clears its history. The next
event recreates that file automatically; preserve wanted logs before deletion.

## Recordings

Copy each complete recording folder. Its name uses UTC session-setup time
and an identifier, or no_rtc if unset. Files start at index zero. Full microphone
and motion files contain 3600 seconds at their nominal sample rates; the last
can be shorter. Recording continues across splits.

Magnetic files split after 72,000 records, nominally one hour at 20 Hz. Their
sensor clock is independent, so magnetic and audio/motion file boundaries do
not necessarily occur together. Match observations using the saved timing and
metadata, not file index alone. Use magnetic CSV converter v0.1.1 or later.

- m*.wav: microphone audio, 16 kHz stereo signed 16-bit PCM, little-endian.
  Channel order: left, right. First file: m0000000.wav.
- i*.wav: motion, 3.2 kHz, six signed 16-bit channels, little-endian.
  Order: gx, gy, gz, ax, ay, az. Ranges: +/-1000 degrees/s and +/-8 g.
  Counts x 0.035 give degrees/s; x 0.000244 gives g. Compare physical units.
- g*.bin: compact raw magnetometer samples, nominally 20 Hz.
- gmeta00.jsn: JSON with magnetic format, units, configuration and timing.
  JSON stores configuration once; BIN retains values, status and timing.
  session.log is the human-readable summary.
- session.log: settings, sample timing, counts and stop reason.

## Root files

- readme.txt: this guide.
- events.log: device events across boots.
- recovery.bin: state needed to recover interrupted recordings.
- faults/: diagnostic .bin/.flt files when a fault occurs.
- recover.bin in a recording folder: recovery information after interruption.

## Setting the clock

Connecting USB alone does not set UTC. Download and extract the clock setter
from the link at the top, finish transfers and close the file-browser window.

1. Connect the detector to USB.
2. Start the tool:
   - Windows: open `detector-clock.exe`. Windows may warn that it is unsigned.
   - Linux x86_64: open a terminal in the extracted folder and run
     `sh ./detector-clock.sh`.
3. Type `SET`, `set` or any mixed case, then press Enter.
4. Check the final **PASS** and reported clock difference. File access remains
   available after the serial port closes; a normal successful run needs no
   cable reconnection.

Linux needs ordinary access to the detector's serial port. The tool waits for
the returning device's permissions to settle. If access remains denied, follow
its specific administrator setup instructions; routine use should not need
sudo. An accepted setting is never repeated just to retry readback. If a failure
leaves the setting unconfirmed, read its final message before trying again.

`--status` checks UTC without setting it. See Synchronisation for timestamp
interpretation and drift.

## Exporting magnetic CSV

Copy the complete recording folder to the computer first, including `g*.bin`
and `gmeta00.jsn`. Download and extract the magnetic CSV converter from the link
at the top. Follow its included guide; output is written to `magnetic_csv`.
On first use, convert one copied recording and open the output in a spreadsheet
to check that its columns and timing suit your analysis.

## Firmware updates

The hourly review candidate has no matching public updater package yet.
Skip the updater test during this review. The linked H7 package is an older
fallback with eight-minute recording files; installing it replaces the current
hourly candidate. Use that fallback only when the maintainer asks you to.

The following steps apply when using the selected fallback package for recovery.

Download the firmware/updater package linked at the top. It contains the selected
image and both Windows and Linux programs for this CoughDetector v1.1.

1. Extract the complete package locally. Stop recording and close file transfers.
2. Connect USB, then press and release BOOT once through its hole.
3. Start the updater:
   - Windows: open `detector-update.exe`.
   - Linux x86_64: run `sh ./detector-update.sh` in the extracted folder.
4. Press Enter when ready. Keep USB connected while it installs, reads back and
   checks the running firmware. Wait for the final **PASS**.

The updater preserves recordings and clock settings. It refuses an incorrect
image or device. Windows may need its exact-device WinUSB driver installed once;
Linux may need an administrator to grant USB access. The package explains these
first-use requirements. No debugger or development checkout is needed.

After an interrupted or failed update, keep USB connected, press and release
BOOT, and run the same complete package again. The MCU's ROM recovery works
independently of the application. Keep its `update-evidence` folder if asking
the maintainer for help.

## Logs

Rows: UTC time, elapsed_ms, event, then key=value fields.

- session.log: elapsed_ms starts at session setup, before file preparation
  and sampling. Negative values identify earlier observations.
- events.log: elapsed_ms starts at boot. event=boot begins a new boot;
  epoch identifies an operation within it.
- seq is shared across destinations during one boot, not a per-file row
  number. A gap in events.log can be filled by rows in session.log.
- utc=invalid_rtc: unset/untrusted clock; elapsed_ms=unknown: no relative time.

Rows follow write order, not necessarily time order: saved observations
(including acquisition anchors) retain their original times when appended
later. Sort an analysis copy if needed.

## Synchronisation

Set the clock before use. Logs use UTC ISO8601/RFC3339 timestamps:
YYYY-MM-DDTHH:MM:SS.sssZ. T separates date/time; Z means UTC.
Bern is UTC+1 in winter (CET), UTC+2 in summer (CEST).
For example, 2026-11-26T11:56:48.614Z is 12:56:48.614 in Bern that day.
Log timestamps remain UTC across daylight-saving changes.

The RTC resolves 1/1024 second (0.977 ms). Resolution, initial setting offset
and drift are separate. Crystal tolerance is 20 ppm at reference conditions:
a constant 20 ppm error means 1.728 s/day or 630.72 s/year. Actual drift,
including load, temperature, aging and calibration, is unmeasured. Account
for the clock tool's initial offset when aligning other equipment.

session.log acquisition_anchor rows give first_lower/first_upper and
last_lower/last_upper bounds. Subtract interval_expand_ms from lower UTC;
add it to upper UTC. Example: [11:56:48.614,11:56:48.661]Z expanded by 2 ms
becomes [11:56:48.612,11:56:48.663]Z, a 51 ms interval. These bracket
acquisition boundaries, separately from RTC resolution/drift. The RTC is
not read per sample. Frame n is nominally n/16000 s after the first frame.

Audio intervals are nominally 62.5 microseconds; motion intervals 312.5,
with hardware 5:1 frame accounting. These are intervals, not synchronization
errors. sensor_timing reports unknown accel/gyro conversion delay versus
audio. Magnetic samples use an independent 20 Hz clock: data-ready/read times
and status are saved, but conversion latency/alignment remain unbounded.
These are not physically simultaneous samples. Audio, RTC and camera rate
errors differ; setting UTC cannot establish 0.1 s alignment over 72 h.

## Opening logs in a spreadsheet

Open logs as delimited text: delimiter Space, with Excel's checkbox
"Treat consecutive delimiters as one" selected. In LibreOffice/OpenOffice
Calc, use "Merge delimiters". Set text qualifier None and all columns Text
to preserve timestamps and large counters. Each key=value token is one cell.
Filter column 3 by event; remove key= to convert values in an analysis copy.
Keep the original logs.

## Event fields

- observed_ms: observation time in milliseconds within that boot.
- format: log grammar version; schema: that record's version.
- reason, d0/d1/d2: event-specific values below.
- fat_utc, phase_ticks: internal calendar fields; use utc for analysis.

Numbers are decimal. Packed values: low=value modulo 65536; high=floor(value/65536).
For signed 16-bit fields, subtract 65536 if 32768 or greater.

## Event types

- boot:
  - reason:
    - 0: no boot error.
    - 1: initial clock unavailable.
    - 2: boot timing failed.
    - 3: timing-counter restoration failed.
  - d0:
    - 0: not initialized.
    - 1: starting.
    - 2: ready.
    - 3: startup failed.
  - d1, RTC result:
    - 0: OK.
    - 1: clock error.
    - 2: clock-access error.
    - 3: unexpected backup charging.
    - 4: access timeout.
    - 5: unsupported clock settings.
    - 6: crystal timeout.
    - 7: initialization timeout.
    - 8: settings readback failed.
    - 9: settings restoration failed.
  - d2, RTC cleanup:
    - 0: OK.
    - 1: settings restoration failed.
- record_start:
  - reason=3: continuous recording.
  - d0: block-count ceiling, not duration in seconds.
  - d1: maximum WAV duration, seconds.
  - d2: maximum records per magnetic file.
- record_stop:
  - reason=4: continuous-recording summary, not the stopping cause.
    Read session_stop reason in session.log: normal, button, shutdown,
    capacity, low_battery or bench (a bounded test).
  - d0: completed acquisition blocks.
  - d1: magnetic records; d2: reserved, normally zero.
- battery:
  - reason:
    - 1: first summary.
    - 2: hourly summary.
  - d0: low=voltage in mV; high=gauge status flags.
  - d1: low=raw average current; high=raw average power (signed).
    Apply gauge scaling for amperes/watts.
  - d2: low=gauge configuration; high=design capacity, not remaining runtime.
- charging:
  - reason:
    - 1: first observation.
    - 2: changed observation.
  - d0: BQ25895 REG0B status. Bits 7:5=input source (0=none,7=output).
    Bit 2=input power good. Bits 4:3=charging state:
    - 0: not charging.
    - 1: precharge.
    - 2: fast charge.
    - 3: complete.
  - d1: previous status byte; 256 means no previous observation.
  - d2: sample counter.
- shutdown:
  - reason:
    - 2: close recording then power off.
    - 3: power off from idle.
  - d0, requested mode:
    - 2: recording.
    - 0: idle.
  - d1, button released:
    - 0: no.
    - 1: yes.
  - d2: reserved, normally zero. This row records the shutdown request.
- recovery:
  - reason=3: interrupted session found.
  - d0: lower 32 bits of recovery sequence; d1: PCM checkpoint;
    d2: magnetic checkpoint.
- fault:
  - reason, reporting subsystem:
    - 2: controller.
    - 3: events/boot.
    - 4: battery-event log.
    - 5: battery sampling.
    - 8: recording recovery.
  - d0/d1/d2: subsystem details; retain row and faults/.
