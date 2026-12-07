# CoughDetector guide

Revision 2026-12-08 / CoughDetector carrier v1.1

Use the main button to start and stop recording. Connect USB to copy complete
recording folders or charge the batteries. Set the clock before a recording that
needs UTC timestamps.

## Downloads

- [Guide PDF](https://github.com/janusnaefus/CoughDetectorClockTools/raw/refs/heads/main/manual/CoughDetector-guide.pdf)
- [Clock setter for Windows and Linux](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/v0.3.0/detector-clock-20261208.zip)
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
- Solid red after a fault: retain `events.log`, the affected recording folder
  and any `faults/` files for support. The
  fault indication remains visible until the fault is cleared.
- A brief red warning can indicate an unset clock. Recording is still possible;
  set UTC before relying on calendar timestamps.

On battery power, a short press wakes both status and battery LEDs for the same
2.4 seconds. A second press within that window starts or stops recording without
extending the window. Actual busy work stays yellow until it finishes; an active
fault stays visible. Recording continues when the ordinary displays go dark.
USB power keeps both displays visible.

The five battery LEDs are to the right of the main button.

- Short press: approximate charge in 20% steps, left to right.
- Charging: completed steps stay white; the next step pulses white.
- All five green: the charge target is reached; ready for use. A valid ready
  indication also appears during a battery-powered wake window.
- All five yellow: remaining charge is unknown; pulsing means charging.
- With USB power but no active charging, the available gauge stays visible.

## Buttons

The main ON button is between the status and battery LEDs.

- Hold for 5-6 seconds, then release, to turn on.
- Hold and release to turn off; an active recording closes first.
- A short press shows status and battery level for 2.4 seconds. A second short press within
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

If it remains unresponsive, release ON and contact the maintainer. Use only
the recovery package selected for that device.

## Charging

Connect a USB-C cable to a computer or a compatible USB power adapter.
Charging works while idle, including without a computer. It stops during
recording. Both battery-temperature inputs can inhibit charging.
Use a compatible 5 V / 3 A USB-C charger for the fastest charging. The
recorder selects its limit from the source advertisement; an ordinary
computer USB connection usually charges more slowly. The total battery
charging ceiling is about 3 A, shared between the two cells. Actual current
falls when the source, either cell or its temperature requires it.
All five green battery LEDs mean the configured charge target has been reached.
Regulation is set to 4.096 V and termination to 384 mA; this does not mean exactly
100% of the cells' rated capacity. Green requires confirmed charge completion
and a fresh 3.996-4.150 V battery reading, not simply low charging current.

The ready indication survives USB removal while fresh battery readings support
it. It clears after 10 seconds below 3.950 V or more than five percentage points
below the charge level captured at completion. A stale reading hides green;
more than 120 seconds without a valid reading discards the retained indication.
A fault or full power cycle also clears it.

White pulses/second show measured amperes: 0.5 A gives one pulse every 2 s,
rounded to 1/12 pulse/s. A dim steady step means no displayable positive
current or no fresh reading; it is not a measured rate. Small current can
be normal near full charge or with limited input; zero can mean full or
inhibited. Monitor/charger failures use red error indication and logs.
If a low battery persistently fails to charge, check source/cable; retain
events.log and the affected recording folder for support.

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

Connecting USB alone does not set UTC. Use the same clock setter for
CoughDetector and DustMonitor. Check the computer's date and time first.
Download and extract the complete package from the link at the top, finish
transfers and close the device's file-browser window.

1. Connect the device to USB.
2. Start the tool:
   - Windows: open `detector-clock.exe`. Windows may warn that it is unsigned.
   - Linux x86_64: run `sh ./detector-clock.sh` in the extracted local folder.
3. If both devices are connected, select the intended device from the numbered
   list. Check its name and serial number on the `Selected` line.
4. Type `SET`, `set` or any mixed case, then press Enter.
5. Check the final **PASS** and clock difference. File access returns automatically.
6. At **Press any key to continue**, press one key to close the tool.

Linux needs ordinary access to the selected device's serial port. If access
remains denied, follow the tool's specific administrator setup instructions;
routine use should not need sudo. An accepted setting is sent only once. If
readback fails, read the final message before trying again.

For command-line use, `--serial 24_HEX_UID` selects a specific device and
`--status` checks UTC without setting it. Redirected/noninteractive runs do not
wait for a final key and require `--serial` when multiple devices are present.
The reported clock difference describes that exchange, not long-term drift.

## Exporting magnetic CSV

Copy the complete recording folder to the computer first, including `g*.bin`
and `gmeta00.jsn`. Download and extract the magnetic CSV converter from the link
at the top. Follow its included guide; output is written to `magnetic_csv`.
On first use, convert one copied recording and open the output in a spreadsheet
to check that its columns and timing suit your analysis.

## Firmware updates

Use only a firmware package selected for this device and recording format.
The linked H7 CoughDetector package is an older fallback with eight-minute
recording files. Installing it replaces the current hourly firmware. Use it
only when the maintainer asks you to; do not install it on DustMonitor.

For an approved matching package:

1. Extract the whole package locally. Stop recording and close file transfers.
2. Connect USB, then press and release BOOT once through its hole.
3. On Windows, open `detector-update.exe`. On Linux x86_64, run
   `sh ./detector-update.sh` in the extracted folder.
4. Follow the package prompt. Keep USB connected until the final **PASS**.

Windows may need its exact-device WinUSB driver installed once; Linux may need
administrator USB permissions. Follow the package's setup instructions.
After an interrupted update, keep USB connected, press and release BOOT and
run the same complete approved package again. Keep its `update-evidence`
folder when requesting support.

## Logs

Both devices use root `events.log` for device history and per-recording
`session.log` for recording history. Rows start with `utc=`, `elapsed_ms=` and
`event=`, followed by space-separated `key=value` fields.

- UTC uses `YYYY-MM-DDTHH:MM:SS.sssZ`. `Z` means UTC, not local time.
- `utc=invalid_rtc` means the clock is untrusted. Use relative times instead.
- In `events.log`, `elapsed_ms` is measured from boot. In `session.log`, it is
  measured from session setup, before preparation and sampling.
- `seq` identifies log emission within a boot; it is not a per-file row number.
  Events can appear in both logs or only one destination.
- `observed_ms` is the saved observation time within the boot. Rows follow
  write order, which can differ from observation order.
- `format` identifies the log grammar; `schema` identifies a record schema
  when present. Keep these fields when importing logs.

Copy original logs before filtering or sorting. Keep a complete recording
folder together so its sensor files and timing records remain associated.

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

Common event names describe the same operations:

- `boot`: device startup and clock state.
- `record_start` / `record_stop`: acquisition start and stop summaries.
- `session_start` / `session_stop`: the recording folder's lifetime and result.
- `battery`: battery observations, including hourly summaries during recording.
- `charging`: changed charger status; `d0` is BQ25895 REG0B, `d1` its previous
  value (256 means no previous value), and `d2` the observation counter.
- `shutdown`: a request to close work and turn off.
- `recovery`: information about an interrupted recording.
- `fault`: a failure; retain the complete row and related files for support.

Charging status is in bits 4:3 of `d0`: 0=not charging, 1=precharge,
2=fast charge, 3=complete. Bit 2 reports input power good. Bits 7:5 report
the input-source classification. A charging-status row is an observation,
not a guarantee that current continues afterward.

## Event types

CoughDetector's compact `reason`, `d0`, `d1` and `d2` fields are
event-specific. Do not interpret the same number as a universal error code.

- `record_start reason=3`: continuous recording. `d1` is the nominal WAV
  duration in seconds; `d2` is the maximum records per magnetic file.
- `record_stop reason=4`: a summary, not the stopping cause. `d0` counts
  acquisition blocks; `d1` counts magnetic records. Read `session_stop reason`
  for `normal`, `button`, `shutdown`, `capacity`, `low_battery` or `bench`.
- `battery reason=1/2`: first/hourly summary. `d0` packs voltage in mV in its
  low 16 bits and gauge flags in its high 16 bits. `d1` packs raw signed
  average-current and average-power words; `d2` packs gauge configuration and
  design capacity. These raw words require gauge scaling; they are not a
  remaining-runtime estimate.
- `shutdown reason=2/3`: close recording then power off / power off from idle.
  `d0` is the requested mode; `d1` records button release.
- `recovery reason=3`: an interrupted session was found. Keep recovery files
  with that session.

For packed values, low=value modulo 65536 and high=floor(value/65536).
Subtract 65536 from a signed 16-bit value of 32768 or greater.
