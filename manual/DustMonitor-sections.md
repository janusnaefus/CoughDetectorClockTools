# DustMonitor guide

Revision 2026-12-18 candidate / DustMonitor carrier v1.0

## Downloads

- [Guide PDF](https://github.com/janusnaefus/CoughDetectorClockTools/raw/refs/heads/main/manual/DustMonitor-guide.pdf)
- [Clock setter for Windows and Linux](https://github.com/janusnaefus/CoughDetectorClockTools/releases/download/v0.3.0/detector-clock-20261208.zip)

Extract computer tools into a local folder before running them. Keep each
package together; do not run a program from the detector's file-browser mount.

## Charging

{{shared}}

If a dock's charger-labelled port neither charges nor lists DustMonitor, use
an ordinary USB data port or a compatible USB-C power adapter instead.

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

## Exporting magnetic CSV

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

Request a DustMonitor-specific firmware package from the maintainer.
Do not use the CoughDetector H7 updater on DustMonitor.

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
