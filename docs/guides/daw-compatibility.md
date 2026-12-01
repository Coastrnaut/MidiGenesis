# DAW compatibility (MG-104)

## Automated (verified on every build)
`oracle.export_bundle` (tests/oracles/bundle_oracle.py) parses each exported bundle with an SMF parser written
independently of the C++ reader and checks: type 1, PPQ, initial tempo, identical end-of-track tick on all
tracks (synchronization), balanced note on/off per track (no stuck notes), note count vs manifest,
per-track files carrying the same tempo map, WAV format/duration, and every manifest SHA-256.

## Observed DAW imports
| DAW | Installed on reference host | Import observed | Result |
|---|---|---|---|
| FL Studio | no | no | pending |
| Ableton Live | no (only the Ableton USB audio driver is present) | no | pending |
| Logic Pro | not available on Windows | no | pending (macOS only) |
| Cubase | no | no | pending |
| REAPER | yes: 7.86/x64 portable, evaluation licence (owner approved 2026-12-01) | yes, 2026-12-01, automated ReaScript import (41 files) | observed: tracks, notes, key ranges, note starts, programs, controller lanes, tempo/meter and markers agree with the independent reader; findings below |

No result is claimed for a DAW until its import has been observed and recorded. The REAPER result is in
`.autonomy/evidence/MG-104/reaper-20261201T2020Z/` (README.md, reports/, comparison.json). CTest
`governance.daw_reaper_reports` re-checks the committed reports against the independent reader without REAPER.

### REAPER findings (observed, not yet changed in the exporter)
- Single-track files (stems, `tracks/NN_*.mid`) import as one REAPER track named after the song title on the
  conductor track, not after the instrument.
- Same-key overlapping notes on one channel (present in several generated parts) are ambiguous in MIDI. REAPER ends
  the sounding note when the key is struck again, so those notes' durations change (counts and starts agree).
- Items end at the last bar with content rather than at End Of Track. All items start at 0, so files stay aligned.

### Re-running the REAPER check
1. Make the exports, write a jobs file (`<input .mid>` TAB `<output .json>` per line), then run
   `powershell -NoProfile -File scripts/daw/run_reaper_import.ps1 -Reaper <reaper.exe> -Jobs <jobs.tsv> -OutDir <dir>`.
   This launches REAPER once, minimized, with a 300 s cap. It answers REAPER's "MIDI File Import" question with expand
   tracks, tempo map and markers, and REAPER is terminated as soon as the reports are written.
2. Put the inputs (with `inputs/manifest.json`) and `reports/` in `.autonomy/evidence/MG-104/reaper-<timestamp>/`,
   then run `python -I scripts/daw/reaper_report_compare.py <run dir> --write`.

## Manual check procedure (per DAW)
1. Export a bundle of the reference song with `midigenesis export <project> --dir <dir> --name <name>`
   (or the studio's File > Export bundle).
2. Import `full_composition.mid` (drag into an empty project, choose "import tempo/time signature" where offered).
3. Verify: tempo 128 BPM, 4/4, 160 bars; seven instrument tracks plus no empty extra tracks; drums on the
   percussion channel; section markers present; last note ends at bar 160; no notes hanging after stop.
4. Import one file from `tracks/` into a project at 128 BPM and confirm it lines up with the full file.
5. Record DAW name, version, OS, date, the checklist outcome and a screenshot path in
   `.autonomy/evidence/MG-104/daw-<name>.md`, then mark the real-validation sub-gate in the ledger.
