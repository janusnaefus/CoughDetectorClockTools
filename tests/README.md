# Shared clock checks

Run `python tests/run_clock_checks.py --out /path/to/new-output` with a C11
compiler available (`--cc` selects it). Windows GNU builds require SetupAPI,
CfgMgr32 and Advapi32; Linux also exercises a real pseudoterminal. These checks
never access USB hardware.

The suite compiles the actual client, tests the CRC/SHA/calendar decoder and
both device identity schemas, and substitutes only the transport/OS workflow
boundary. It checks explicit selection among two devices, no implicit write,
one SET, returning-device permission waits, unchanged UID, readback counters,
FINISH/close failures and redirected use. Linux PTY checks select Dust, enter
mixed-case SET, dismiss with one ordinary/control key and compare terminal
attributes before/after.

Windows r3 and Linux r2 passed on 7 December 2026. The first physical Dust check
exposed a missed transport distinction: its128-byte raw CDT2 reply was wrongly
read as a192-byte Cough envelope. No SET was sent. The corrected tests exercise
the real frame receiver with fragmented128/192-byte streams, a truncated frame,
family/UID refusal and the unchanged Cough SHA check. SET now uses the freshly
queried previous sequence+1, as required by Dust; exhaustion refuses a write.
The corrected package at source `2489558` passes actual dual-device refusal,
one exact-UID Dust SET, UTC readback (-14 to -12 ms during this exchange),
FINISH and automatic MTP return with two matching README/events reads.
The readback helper initially refused its mismatched destination; only that
file read was corrected and repeated, without another SET. Cough identity
and FINISH pass with the same repaired package. Compact evidence is in
`shared-clock-physical-20261207.json`. Linux still needs attended exact-Dust
USBIP UAC for its physical setting/file-return check.
The existing Linux permission diagnostic is unchanged. Windows product labels
use the bus-reported device description; the selected MCU UID and protocol
family are verified before any SET. See Microsoft's
[property documentation](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/devpkey-device-busreporteddevicedesc).
