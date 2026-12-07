# Converter verification

Public release magnetic-csv-v0.1.0 uses the previously tested r2 ZIP unchanged:
20,191,471 bytes, SHA256
`d34947c4abc55e49a79d21197034ee8995a84fa41379a14841b5d8df24f9fd0f`.

Windows CLI/file-picker use passed; the binary is unsigned. Linux x86-64 is
statically linked, with no ELF interpreter/dynamic dependencies, and passed
nine tests on Ubuntu24.04. Other distributions/kernels are untested. Real407-
and13411-record/two-chunk examples produced identical platform outputs and
reconstructed every input BIN byte; the exact metadata bytes were preserved.
Tests cover signed/64-bit extremes, absence versus zero, corruption/truncation,
flags, mixed sessions, Unicode/case handling and existing-output protection.
The tool does not qualify sensor acquisition, alignment or metadata semantics.

The release includes complete utility source, rebuilding/relinking instructions,
runtime notices and the matching glibc2.39-0ubuntu8.9 source/Ubuntu patches.
Only converter files are published here; test recordings are not distributed.

## Hourly-file release 0.1.1, 7 December 2026

The updated source accepts 72,000 records per chunk, retaining support for
smaller files. Windows passes 10 native tests with one Linux-only case skipped;
Linux passes all 11. A complete 72,000-record CSV export reconstructs the input
BIN byte for byte; a 72,001-record file is rejected without an export. Existing
corruption, session, absence/zero, Unicode and overwrite checks also pass.

The prepared package is `detector-magnetic-csv-hourly-20261206.zip`, 20,206,175
bytes, SHA256 `edc0bc25587c726caf5bf0c1519157bf516ec5378a3ef56c73697bc09ca1a716`.
It includes both executables, utility source, licences and the exact linked
glibc `2.39-0ubuntu8.12` source, verified against signed Ubuntu source indexes.
Linux remains static with no ELF interpreter or dynamic runtime dependency.
[Package verification](hourly-package-verification.json) records all hashes.
Published7December after independent archive/source checks and a packaged Linux
72000-record byte-exact round trip;72001 records are rejected.
No device access or private test recordings are part of this package.
