# Analysis: Chord symbols come back from a MIDI file

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T004 |
| FR-002 | T001, T003 |
| FR-003 | T001, T002, T009 |
| FR-004 | T001, T004 |

| Finding | Severity | Result |
|---|---|---|
| The analysis of 2026-12-12 was written before the import existed (T003 waited for another feature). FR-002 was then not met. | high | T003 is done since d46f70bdd; tried by hand below. |
| The spec did not say where a damaged mark is reported. `analyze` shows no import warning. | medium | FR-003 and an edge case name the places. |
| A chord without a length, or with a name longer than 64 bytes, does not come back, and the spec did not say so. | medium | Edge case; the long name is in the test (T009). |
| FR-001 did not name the commands, SC-001 not the songs. | low | Named. |

Tried by hand on 2026-12-13 with the built command line: a generated jazz song has its 8 chords again after `--song-marks` and an import (share of chord notes as in the project, 0 without marks); a mark
damaged by hand is named by `validate` and counted by `studio info`. The tests were not run.

Coverage 4 of 4 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
