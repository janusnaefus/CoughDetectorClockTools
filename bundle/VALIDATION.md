# UI18 combined tools candidate

The single ZIP is assembled and passes offline Windows/Linux checks. It is
**not yet published**: final candidate selection,
on-card guide refresh and actual public-download check remain. The future
`tools-v0.4.0` link in the candidate manuals is reserved, not a tested asset URL.
The current public `main` and existing releases are unchanged.

Archive: `detector-tools-20261219.zip`, 23,652,961 bytes, 83 members, SHA256
`e09f7c0621490adc2ec001809e8c800af0513d18b8badaa3dbd40cf9bed29101`.
The retained candidate and receipts are on SD_004 under
`CoughDetectorEvidence/live/Shared/UI18-combined-tools-r1-20261219`.

The layout separates `clock/`, `magnetic-csv/`, `firmware/C_001/`,
`firmware/D_001/` and `manuals/`. Every member is checksummed. Existing updater
directories contain test readbacks, so assembly copies only a fixed reviewed
allowlist. No updater evidence folder, recording, repository history or host
configuration is included. The existing converter release was downloaded through
its public asset link and matched its pinned archive and all member hashes.

`selection.json` binds both products, full UIDs, ROM identities, source/build
versions and images. Successful physical receipts must match each selected image
and establish programming, 384 KiB readback, unchanged suffix and returned identity.
Those actual Windows updates already passed on C_001 and D_001; the package
contains the identical executables and firmware. This does not claim a physical
Linux update or completed UI/endurance qualification.

Verification on the freshly extracted ZIP:

- Windows and Ubuntu/WSL: clock self-test, both updater `--check` runs and
  converter command-line launch/error handling pass without USB access.
- Existing converter regressions: Windows 10 passed plus one platform-specific
  skip; Linux all 11 passed. Coverage includes full hourly chunks, older format,
  uppercase/lowercase filenames, corrupt input, absent values and output retention.
- The latest copied Cough magnetic file converts to identical 1,600-row,
  17-column CSV on both systems. Header plus every raw record reconstructs the
  original BIN exactly; metadata and input files remain byte-identical.
- Assembly rejects a wrong UID, wrong image, missing physical readback and an
  extra unreviewed audio member before creating output.
- Generated PDF pages were visually inspected: Cough pages 1/4 and Dust pages
  1/5. The shared Markdown master and Dust-only overrides remain canonical.

`build_bundle.py` takes `--clock`, `--clock-record`, `--cough`, `--cough-receipt`,
`--dust`, `--dust-receipt`, `--magnetic-zip` and a fresh `--out` directory. Input
updater packages are produced by the firmware repository's
`tools/build_current_detector_update.py`; the converter verification record is
`magnetic-csv/hourly-package-verification.json`. Only candidate staging is enabled.

Before final publication, refresh any changed image and its real updater proof,
regenerate the card guides from the same masters, synchronize the README's main
download link, publish the release, then download that user-facing ZIP and repeat
extraction/hash/launch checks. Packaging must not interrupt an admitted endurance
recording. This work accessed no board, fixture, switch or MSO.

## 19 December guide follow-up

Current FULL histories and the extracted candidate's actual clock busy/ready/file
return passed on both devices within the [reported limits](https://github.com/janusnaefus/CoughDetectorFirmware_STM32U5A5/blob/91f00d82/reports/UI18_FULL_history_and_clock_20261219.md).
Manual source `94e4ff6` removes development-status wording from user instructions;
qualification remains in the manifest and this record. Regenerated Cough pages
1/4 and Dust pages 1/5 were visually checked. The archive described above retains
its original guides; it is not the forthcoming replacement package.

Guide-only images now build with exact embedded text: Cough `06fe6bf2` /
`a4b540fa150e7cd3c9f9493cbefd7e5424a009e6e7cbd5bfb8ffeef15723fc19`,
Dust `2e9f13e` / `71568c805e52c2a00b4128b532587b7f27274f30b85b8938c7ee1580f812a460`.
Both actual Windows updater/full 384 KiB readback/unchanged suffix/returned
identity checks now pass. Both on-card guides match the packaged text exactly.
Cough used one guide deletion and normal startup; Dust's read-only MTP required
the bounded SD031 guide maintenance route and byte-exact image restoration.
See the [physical result](https://github.com/janusnaefus/CoughDetectorFirmware_STM32U5A5/blob/worker/overnight/reports/UI18_combined_guide_images_20261219.md).

The **replacement** candidate is 23,653,279 bytes, 83 members, SHA256
`c2b17be8cfcd8382a349b600dfe0b45310de7336da6085be2c7fe3cac52a37e8`.
It is retained on SD_004 in `live/Shared/UI18-combined-tools-r2-20261219`.
Fresh extraction verifies every member, both exact embedded guides and eight
Windows/Linux offline launches. Clock and converter members are byte-identical
to the first candidate, so the previously recorded converter regression and
actual 1,600-record round trip are reused. The selected firmware manifest states
the remaining charge-only and standalone qualification limits.

The prepared root README uses the combined bundle link, but public main/releases
are unchanged. The user-facing download test remains pending publication of a
qualified payload; neither this local ZIP nor a GitHub page is that test.
