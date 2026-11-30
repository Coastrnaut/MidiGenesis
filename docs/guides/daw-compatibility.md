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
| REAPER | no | no | pending |

No DAW result is claimed until a person performs the import below and records it.

## Manual check procedure (per DAW)
1. Export a bundle of the reference song with `midigenesis export <project> --dir <dir> --name <name>`
   (or the studio's File > Export bundle).
2. Import `full_composition.mid` (drag into an empty project, choose "import tempo/time signature" where offered).
3. Verify: tempo 128 BPM, 4/4, 160 bars; seven instrument tracks plus no empty extra tracks; drums on the
   percussion channel; section markers present; last note ends at bar 160; no notes hanging after stop.
4. Import one file from `tracks/` into a project at 128 BPM and confirm it lines up with the full file.
5. Record DAW name, version, OS, date, the checklist outcome and a screenshot path in
   `.autonomy/evidence/MG-104/daw-<name>.md`, then mark the real-validation sub-gate in the ledger.
