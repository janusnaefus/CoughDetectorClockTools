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

Windows r2 and Linux r1 passed on 7 December 2026. Physical Dust Windows/Linux
setting and actual two-device discovery remain pending at this checkpoint.
The existing Linux permission diagnostic is unchanged. Windows product labels
use the bus-reported device description; the selected MCU UID and protocol
family are verified before any SET. See Microsoft's
[property documentation](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/devpkey-device-busreporteddevicedesc).
