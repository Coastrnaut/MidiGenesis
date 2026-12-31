# Research: MG-4575

## R1. The four, by run on fc642405e1

| Chart | Output today |
|---|---|
| `BEND` after the notes | `chart.control.outside line 8: BEND is never played: it comes after the last notes of pattern 'a' ...` |
| `BEND 9 0 > -2 4` under a 16-step note | nothing |
| `mute KIT` with PERC | nothing from the mute; 8 PERC notes gone |
| notes in bars 1 and 4 | only `midi-export`: `no notes start in bar 2 3 (fine if meant)`; 3839 silent ticks |

## R2. Where to look

- **Decision**: the built chart. **Rationale**: a bend's end, a ringing note and a silence are known only there. **Alternative**: the reader's lines,
  as for unplayed controls; it doesn't know the places.

## R3. Do they fail a check?

- **Decision**: no. **Rationale**: a fall-back, a mute and a stop can be meant; `--strict-warnings` is used by unattended runs, which would stop.
- **Alternative**: count them. A later choice of the owner.

## R4. One rule for silence

- **Decision**: move the judge's rule and share it. **Alternative**: a second copy; two limits would drift apart.

## R5. Which lanes of a mute are a surprise?

- `mute KIT` covers KICK, SNARE, HATS, CYM, TOMS, CONGA and PERC in funk. The first five are what people call a drum kit.
- **Decision**: name notes whose own pattern isn't a KIT pattern, as `over` does. **Alternatives**: a fixed list of five lanes (it would name a conga that
  somebody wrote into the KIT pattern, and be a second rule beside `over`); change what KIT covers; that changes songs.

## R6. The second bend

- The return to 0 stands 30 ticks after the bend's end. Research measured 3.5 as letting go early and 3.7 as right for a note to step 17.
- **Decision** (ruling 323): 0.3 of a sixteenth before the written end, at the latest at the pattern's end, worked out for each note, because the program always waits 30 ticks, whatever
  `unit=` is. **Alternative**: a fixed 3.5; wrong for every other note.

## R7. Why not in the chart's list of problems

- That list goes into the check, its rules version, the stored record and `factory.judge.warnings`. **Decision**: fields of the built song, as `takeWins`.
  **Alternative**: notes under a new rules version, as in MG-4501; more work and nothing gained for a warning that two commands print.

## R8. Who reads the export's error output (T001, read at b4f2027054)

- `midi-export` prints each unplayed control on standard error already, as `warning CODE: line N: TEXT`, and counts it in `warnings=N`. The place goes into this line; it isn't
  printed a second time.
- tests/cli/chart_early_note_bytes.cmake compares the hash of the error output of 240 exports with a table made before. It now takes out what has been added since then: the place of an
  unplayed control, and the lines of MG-4575 and MG-4576. The table stays.
- tests/cli/chart_diagnostics.cmake looks for `SEVERITY CODE: line N: `, which stays. tests/cli/chart_bytes_mg3527.cmake doesn't compare the output of `midi-export` or `chart lint`.
- The review scripts pass on the first 360 characters of the error output of a refused export. The new warnings come after the last refusal.

## R9. The four charts and the readers on main (T001, by reading at 95c99dd388, 2026-12-31; no program run)

What the four charts of R1 print now. tests/cli/chart_warnings_place.cmake holds the exact words and passes only with them:

| Chart | `chart lint` | `midi-export` |
|---|---|---|
| `BEND` after the notes | the old text with its place in front, on standard output; exit 5 | the same text and place as a warning on standard error; counted in `warnings=1` |
| `BEND 9 0 > -2 4` under a 16-step note | `warning chart.bend.falls_back` with the control that holds it | the same line |
| `mute KIT` with PERC | `warning chart.mute.more_lanes`: PERC, 8 notes | the same line |
| notes in the first and last bar of a section | `warning chart.song.silence` with first and last song bar | the old line `no notes start in bar ...` and the same warning |

The last three stand on standard error, change no exit code and no count, also with `--strict-warnings`.

Who makes or reads these warnings:

- src/: `analysis::songWarnings` (src/analysis/song_silence.cpp:74) has two callers, `chart lint` (src/cli/chart_identity_cli.cpp:73) and `midi-export`
  (src/cli/main.cpp:3041, after the last refusal). `chart lint --json` has them in `warnings`. Nothing else in src/ reads the lines.
- The assistant tool `chart.export_midi` (src/mcp/tools/mgl_tools.cpp:1066-1090) builds its own list from the problems of the chart. So an assistant that exports
  a chart does not see the three new warnings. FR-006 names the two commands only.
- scripts/: no script calls `chart lint`. `midi-export` is called by scripts/experiments/review/chart_review.py (135, 140, 588, 610), arm.py (272),
  coverage.py (177), experiment.py (808) and morph.py (126), and by their tests in review/tests/. These scripts read standard
  error only after a refusal, and then no new warning has been printed.
- tests/cli/: chart_warnings_place.cmake compares the new lines; chart_early_note_bytes.cmake takes them out before it compares its hashes (R8).
