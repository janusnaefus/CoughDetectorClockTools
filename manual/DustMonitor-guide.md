# DustMonitor guide

Revision 2026-12-19 candidate / DustMonitor carrier v1.0

This guide accompanies the identity-format candidate, which is awaiting final
hands-on validation. Use the firmware package selected by the maintainer.

Use the main button to start and stop recording. Connect USB to copy complete
recording folders or charge the batteries. Set the clock before a recording that
needs UTC timestamps.

## Downloads

- [Guide PDF](https://github.com/janusnaefus/CoughDetectorClockTools/raw/refs/heads/main/manual/DustMonitor-guide.pdf)
- [Windows/Linux tools and device firmware](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/tools-v0.4.0/detector-tools-20261219.zip)

Extract the whole tools ZIP into a local folder. Use `clock/` for UTC setting
and `firmware/D_001/` for this registered DustMonitor's update. PM and SHT files
already are CSV. Keep the package together and run tools from the local folder.

## LEDs

The status LED is the single LED to the left of the main button.

- Green: ready on battery power.
- Blue: ready with USB power, from a computer or a charger.
- Yellow: busy booting, preparing or closing a recording, or accessing files.
- Pink: recording.
- Red while ON is held with USB connected: USB power disables the gesture.
- Solid red after a fault: retain the device's `_EVENTS.LOG`, the affected
  recording folder and any diagnostic files for support. The
  fault indication remains visible until the fault is cleared.
- A brief red warning can indicate an unset clock. Recording is still possible;
  set UTC before relying on calendar timestamps.

On battery power, the normal status and battery display lasts five seconds.
While a normal ready or recording display is already visible, one short press
starts or stops recording. This also applies to the normal display after startup
or after busy work finishes. From darkness, the first press only wakes the
display; release it, then press again to act. Busy, USB and fault feedback do not
arm a recording command. Busy work stays yellow until it finishes; an active
fault stays visible. Recording continues when the normal displays go dark.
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
- From darkness, a short press shows status and battery level for five seconds.
  Release, then press again within the window to start or stop recording.
- If the normal ready or recording display is already visible, one short press
  acts immediately; there is no extra wake press.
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
the device's `_EVENTS.LOG` and the affected recording folder for support.

If a dock's charger-labelled port neither charges nor lists DustMonitor, use
an ordinary USB data port or a compatible USB-C power adapter instead.

## Device identity

Registered units use an ID such as `C_001` for CoughDetector or `D_001` for
DustMonitor. New recording folders and root files start with that ID. An
unregistered MCU uses `C_` or `D_` followed by its complete 24-digit factory UID.
Boot and session-start log rows retain both the readable ID and full UID, plus
the firmware identity. Compare those fields when handling multiple units.

The ID follows the MCU. Changing cards or setting the clock does not assign a
new ID. Compatible firmware updates preserve the registry; replacing the MCU
requires explicit registration. Do not rename older recordings or logs to make
them look like a different unit's files. Older files may be unprefixed or use
lowercase names and remain readable in their original form.

## Using the card

Stop recording before computer access; recording inhibits USB access and
charging. Copy whole folders; eject/unmount before unplugging. Turn off
before removing the card. Back up wanted data before deletion.

DustMonitor currently provides read-only file access over USB. To delete files,
turn it off and use the card in a computer's reader. Return the FAT32 card
before turning the device on. Deleting the device's `_EVENTS.LOG` clears its
history; the next committed event recreates it. Disconnecting USB closes access
and turns the device off; hold ON normally to restart. USB connected during
recording does not expose files or charge; removing it requests a clean stop and
shutdown.

## Recordings

Each recording starts with the unit's ID, for example
`D_001_YYYYMMDD_HHMMSS_20261207_nn`, using UTC session-setup time. The final `nn`
distinguishes sessions created within the same second. An untrusted clock
produces a `D_001_NO_RTC_20261207_nn` name. Unregistered MCUs use their full UID
in place of `D_001`.

- `P0000000.CSV` onward: particulate measurements from PMS7003.
- `S0000000.CSV` onward: temperature/humidity measurements from SHT40.
- `SESSION.LOG`: lifecycle, battery, timing, hourly split and beep events.

Both sensor tables split at the same nominal one-hour PM-clock boundary.
The final pair can be shorter. Sequences continue across splits; they do not
restart at zero each hour. Copy all files in the folder.

PM frames are saved as received, approximately one per second rather than a
fixed sampling grid. Use successive `rx_checkpoint_us` values and `gap_us` to
measure the cadence in your recording. The first 30 seconds after sensor wake
are retained with `warmup_lt30s=1`; exclude them when settled readings are needed.

SHT40 attempts have a nominal one-second interval with the heater off. PM and
SHT use independent timing observations. File index and row number do not
identify simultaneous measurements. Failed/canceled SHT attempts remain visible;
their measurement fields are empty instead of repeating an older value.

The device emits a short 4 kHz tone at recording start and each nominal hour.
The `beep` log row preserves its timing bounds for comparison with other
equipment; it is not an exact acoustic-arrival timestamp.

## Root files

These examples use `D_001`; substitute the unit's registered or full-UID prefix.

- `D_001_README.TXT`: this guide.
- `D_001_EVENTS.LOG`: device events across boots.
- `D_001_RECORD.STA`: the latest session's completion marker. Keep it on the card.

After an interrupted recording, DustMonitor preserves the old folder and starts
idle. A new recording requires a new accepted button command and uses a new
folder. The previous marker is diagnostic only. Closed hourly chunks remain,
but data in the final unsynchronized chunk may be missing; no missing samples
are reconstructed. Keep the old files and logs for analysis. Older firmware may
also have produced `recover.bin`; retain that historical file with its folder.

## Setting the clock

Connecting USB alone does not set UTC. Use the same clock setter for
CoughDetector and DustMonitor. Check the computer's date and time first.
Download and extract the complete package from the link at the top, finish
transfers and close the device's file-browser window.

1. Connect the device to USB.
2. Open the package's `clock/` folder and start the tool:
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

## Importing sensor CSV

PM and SHT files already are comma-separated tables; no converter is needed.
Open each as delimited text in Excel or LibreOffice Calc:

1. Select comma as the separator and a decimal point for numeric values.
2. Use the first row as column names. Current files have exactly one header
   followed only by rectangular data rows: 21 columns for PM, 16 for SHT.
   There are no comment lines, operational events or footer rows in these CSVs.
3. Preserve empty fields. Failed or canceled SHT attempts keep their status and
   timing columns with empty measurement fields; never substitute an older sample.
4. Import timestamps/counters as text if your spreadsheet would round them.
   Convert only the columns needed for analysis in a separate copy.

Keep `SESSION.LOG` beside the CSVs. It records schemas (`pm_schema=2`,
`sht_schema=3`), configuration, the UTC anchor, each file's hourly bounds and
closed byte count, and terminal sensor accounting. An empty file has its header
only. A fault-ended file can contain valid rows but is not a complete recording;
check the final log events and `complete_recording` before using it as one.
CSV numeric fields contain decimal integers or explicit empty values, with comma
separators and no quoted text fields. Sequences continue across hourly files.

Historical files may contain `#` metadata, clock anchors, chunk bounds and
completion comments. For those files only, ignore comment lines for table import
and use the first remaining row as column names. Keep the original comments and
files for historical validation; do not rewrite them to match the current format.

PM columns include:

- `sequence`, `rx_checkpoint_us`, `checkpoint_kind`, `gap_us`: frame order
  and receive observations. Times are nominal microseconds, not the sensor's
  internal conversion time.
- `warmup_lt30s`, `version`, `error_code`: warmup and sensor status.
- `pm1_cf1_ug_m3`, `pm2_5_cf1_ug_m3`, `pm10_cf1_ug_m3`: CF=1 mass values.
- `pm1_atmos_ug_m3`, `pm2_5_atmos_ug_m3`, `pm10_atmos_ug_m3`: atmospheric
  mass values. Both groups use micrograms per cubic metre; retain their labels.
- `count_gt0_3um_per_0_1L` through `count_gt10um_per_0_1L`: cumulative
  particle counts above the named size, per 0.1 litre.
- `checksum`, `dma_end_offset`: retained integrity/receive metadata.

SHT columns include:

- `attempt`, `status`, `error`, `crc_error`: attempt order and result.
  `status=1` is a valid sample; `0` is failure and `2` canceled.
- `temperature_mC`: divide by 1000 for degrees Celsius.
- `humidity_milli_pct`: divide by 1000 for percent relative humidity.
- `temperature_ticks`, `humidity_ticks`, `rh_clip`: raw sensor values and
  the humidity-clipping flag.
- `rtc_before_ms`, `pm_elapsed_us`, `rtc_after_ms`: observations bracketing
  the independent RTC and PM clocks. `generation` identifies the conversion.
- `command_done_rtc_us`, `read_start_rtc_us`, `read_done_rtc_us`: command/read
  timing in the RTC-based clock, in nominal microseconds.

## Firmware updates

Open the matching device folder under `firmware/`: `C_001/` for the registered
CoughDetector, `D_001/` for the registered DustMonitor. Check the product and full
24-digit MCU UID in its README against your unit. Each updater is bound to that
device and its adjacent image. Another unit needs its own matching package.

For an approved matching package:

1. Extract the whole package locally. Stop recording and close file transfers.
2. Connect USB, then press and release BOOT once through its hole.
3. In the matching device folder, open `detector-update.exe` on Windows or run
   `sh ./detector-update.sh` on Linux x86_64.
4. Check the displayed product/UID and follow the prompt. With multiple devices
   in ROM update mode, use the explicit `--serial` command in that README.
5. Keep USB connected until **PASS**, which confirms programming, flash readback
   and the returning application's identity. Existing SD files are retained.

Windows may need its exact-device WinUSB driver installed once; Linux may need
administrator USB permissions. Follow the package's setup instructions.
After an interrupted update, keep USB connected, press and release BOOT and
run the same complete approved package again. Keep its `update-evidence`
folder when requesting support.

## Logs

Both devices use root `<ID>_EVENTS.LOG` for device history and per-recording
`SESSION.LOG` for recording history. Rows start with `utc=`, `elapsed_ms=` and
`event=`, followed by space-separated `key=value` fields.

- UTC uses `YYYY-MM-DDTHH:MM:SS.sssZ`. `Z` means UTC, not local time.
- `utc=invalid_rtc` means the clock is untrusted. Use relative times instead.
- In the root event log, `elapsed_ms` is measured from boot. In `SESSION.LOG`, it is
  measured from session setup, before preparation and sampling.
- `seq` identifies log emission within a boot; it is not a per-file row number.
  Events can appear in both logs or only one destination.
- `observed_ms` is the saved observation time within the boot. Rows follow
  write order, which can differ from observation order.
- `format` identifies the log grammar; `schema` identifies a record schema
  when present. Keep these fields when importing logs.
- Boot and session-start rows include `product`, `device_id`, `uid`, `firmware`
  and `registered`. Keep these provenance fields with copied recordings.

Copy original logs before filtering or sorting. Keep a complete recording
folder together so its sensor files and timing records remain associated.

## Synchronisation

Set UTC before use. Logs use `YYYY-MM-DDTHH:MM:SS.sssZ`; `Z` means UTC.
Bern is UTC+1 in winter (CET), UTC+2 in summer (CEST). Log timestamps remain
UTC across daylight-saving changes.

The RTC resolves 1/1024 second, about 0.977 ms. Resolution, setting offset
and drift are different quantities. A constant 20 ppm clock error would
accumulate 1.728 seconds per day. Use the clock tool's reported initial
offset and measured drift when aligning other equipment.

The `acquisition_anchor` event in `SESSION.LOG` places a coherent RTC reading
between `pm_before_us` and `pm_after_us`; it does not timestamp every sensor
conversion. SHT rows provide additional clock and command/read brackets.
The event retains `utc_stamp`, `utc_subsecond_ticks` and the raw `rtc_ssr`;
invalid wall time is stated explicitly. Historical files retain their original
`# UTC_ANCHOR` rows instead.
PM receive times include interrupt/service latency. Beep logs provide
electrical timing bounds, while sound propagation adds further delay.

Use those observations to align the data. Do not assume PM, SHT, UTC and a
camera have identical rates or physically simultaneous samples.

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

DustMonitor retains the common event names and adds sensor-specific fields:

- `session_start`: `rtc_valid`, `chunk_seconds` and session `path`.
- `file_layout`: names of the PM/SHT tables and comma separator.
- `acquisition_anchor`: `rtc_valid`, `rtc_monotonic_ms`, `pm_before_us` and
  `pm_after_us` connect the independent clocks.
- `record_start`: continuous recording (`reason=3`), `pm_rate=as_received`
  and `sht_nominal_period_ms`.
- `record_stop` / `session_stop`: `pm_frames`, `sht_rows` and
  `complete_recording`. `record_stop` uses `reason=4` for the continuous
  recording summary. `session_stop` names `button`, `shutdown`, `capacity`,
  `bench` or `acquisition_fault`. The separate `pm_end_reason` retains the
  sensor controller's raw code: `7` an explicit stop request, `9` capacity
  and `1` a bounded duration. Retain a nonzero fault `code`.
- `battery`: `valid`, `voltage_mV`, `soc_percent`, `remaining_mAh`, `full_mAh`,
  `sample_id` and `age_ms`. Use the physical values only when `valid=1`.
- `chunk`: the new `index` and nominal `boundary_us`.
- `beep`: `scheduled_us`, command/read bounds, `cycles`, `frequency_hz`,
  `aborted`, `edge_seen` and `skipped`. Times use the named PM nominal clock.
- `prior_marker`: the prior session and `marker_id`, with `diagnostic_only=1`,
  `tail=preserved_unknown`, `clean_stop_unproven=1` and `auto_start=0`.
  This describes retained history; it does not declare the previous tail complete.
  Older images used `recovery` rows with `complete_prior_recording=0`.
- `fault`: failure details or a count of events that could not be retained.

`complete_recording=1` marks a cleanly closed acquisition. It does not make
failed/canceled sensor rows valid. Keep their explicit status when analysing data.
