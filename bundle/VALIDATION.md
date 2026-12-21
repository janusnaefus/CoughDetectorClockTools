# Combined tools qualification

The selected package contains the physically verified Cough and Dust firmware,
shared Windows/Linux clock tools, magnetic converter, editable/PDF/text manuals,
sources and runtime notices. It is staged for tools-v0.4.0 publication. Actual
public-download and extracted-launch checks remain the final publication step.

Archive: `detector-tools-20261219.zip`, 23,653,440 bytes, 83 members, SHA256
`5db9b8547f3557b4f9eb1d5d2fab022e494fcb798ad587e66096e07f3c03a44e`.
The 21 December refresh changes only selection/qualification metadata and its
checksums. Every executable, firmware image and manual is byte-identical to the
19 December replacement candidate. `verification.json` records exact comparison
and reused receipts. Earlier archives remain evidence, not the selected download.

## Device and package evidence

- Exact current images: Cough06fe6bf2/a4b540fa and Dust2e9f13e/71568c80.
  Both actual Windows updates passed full384KiB readback, unchanged flash suffix,
  full UID/product identity and ordinary application return. Both on-card guides
  match the generated packaged text. No active recorder was reflashed.
- Bounded UI/recording and Windows/Linux clock SET, busy/ready and automatic
  file return pass within their recorded scope.21December added both actual
  OFF-to-known3A charge-only startups, source/electrical guards and optical
  FULL/ready indications. Complete battery cycles and broader remaining product
  release qualification are pending, and are stated in the manifest.
- Fresh19December extraction checked every member and eight Windows/Linux
  clock/updater/converter offline launches. Converter regressions passed10 plus
  one Windows platform skip and all11 Linux cases; an actual1,600-record magnetic
  BIN reconstructs exactly from the17-column CSV on both platforms. Those bytes
  are unchanged and the results are reused.
- The unchanged builder rejects wrong UID, wrong image, absent physical readback
  and unreviewed audio members. Its fixed input allowlists exclude recordings,
  updater evidence, repository history and local credentials/configuration.
- Generated Cough PDF pages1/4 and Dust1/5 were visually inspected. Shared
  Markdown and Dust overrides remain canonical; no concurrent manual edits were
  found in the latest fetch. No Linux physical updater pass is newly claimed.

[Current image and guide proof](https://github.com/janusnaefus/CoughDetectorFirmware_STM32U5A5/blob/worker/overnight/reports/UI18_combined_guide_images_20261219.md).
[Charger/start admission](https://github.com/janusnaefus/CoughDetectorFirmware_STM32U5A5/blob/3d1c596f/reports/UI21_launch_admission_20261221.md).

## Reproduction and retention

`build_bundle.py` takes verified clock/updater directories and their physical
receipts, the pinned magnetic converter archive and a fresh output directory.
`selection.json` binds each product, full UID, ROM identity, source/build/image and
embedded guide. Assembly verifies all input hashes, exact allowlists and complete
ZIP readback. It stages a candidate; publication is a separate recorded action.

The selected ZIP, metadata-refresh comparison and source helper are retained on
verified SD_004 under `CoughDetectorEvidence/live/Shared/UI21-combined-tools-r1-20261221/`.
The preceding full extraction/launch receipts remain under19December r2; the
converter regression and round trip remain under r1. Future publication must
verify the anonymous user-facing download, all member hashes and extracted
Windows/Linux offline launches before claiming the download ready.
