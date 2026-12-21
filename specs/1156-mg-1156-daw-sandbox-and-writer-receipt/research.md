# Research: DAW sandbox and writer receipt

- **R1 Isolation.** Decision: REAPER's `-cfgfile <run>/config/reaper.ini` points it at a scratch settings file in the
  run folder; `-new` opens an empty project and the import script quits without saving. Rationale: the user's settings
  folder is then neither read for configuration nor written. Alternative rejected: a portable REAPER copy (an install,
  an owner decision under FR-010).
- **R2 Host role.** Decision: an output is `host` only when it is a report written by the import script inside REAPER
  (it carries `reaper_version`) and it records the input's sha256 (`input_sha256`, passed in the job list and echoed by
  the script). Everything else in the run folder (copied inputs, the runner log) is `writer`. Alternative rejected:
  hashing inside Lua (no SHA-256 in REAPER's Lua; a hand-written one adds an unreviewed second implementation).
- **R3 Host build.** Decision: REAPER's `reaper.GetAppVersion()` from the first host report plus the sha256 of the
  executable given in `-DREAPER`. Rationale: FR-013.
- **R4 NOT RUN.** Decision: no sandbox root, or no run folder with `receipt.json`, prints NOT RUN and exits 77 (MG-1142);
  CTest registers `SKIP_RETURN_CODE 77`.
- **R5 Fixtures.** Decision: a test program writes F01-F12 as Standard MIDI Files by hand-built bytes (so F08, F10 and
  F11 can hold what the product writer would never write) and checks each with the independent SMF reader; F12 uses 64
  tracks. All 12 can be written; none is listed as missing.
- **R6 Exact comparison.** Decision: the receipt check uses the exact schema 2 comparison of `daw-reaper-reports` (MG-1088)
  beside its load check. Rationale: one comparator for both, and it already has no tolerance. Consequence: a real run of a
  fixture that REAPER changes on import (for example a zero-length note) is a finding, which is the point of the comparison.
- **R7 User profile.** Decision: list name, size and time of the files in `%APPDATA%/REAPER` before and after. Alternative
  rejected: hashing them, which would open the user's files. Limit: another REAPER that is open writes there too, so the
  finding names both causes.
- **R8 Stand-in program.** Decision: test the runner with a small program that writes planted reports. It says nothing about
  REAPER itself; the operator run (T009) does.
