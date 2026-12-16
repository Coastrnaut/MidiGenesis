# Analysis: Open a MusicXML score as a song

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program and the tests.

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002 |
| FR-002 | T001, T002 |
| FR-003 | T001, T002 |
| FR-004 | T004, T005, T012 |
| FR-005 | T003, T010, T011 |

| Finding | Severity | Result |
|---|---|---|
| `lanes export`, `lanes album` and `adherence` take a MIDI file as their song, but read a score as a damaged MIDI file. The documentation promised that all such commands read it. | high | Corrected (T010, T011). |
| A score in UTF-16, which other programs may write, was called not well-formed. | medium | It is named as UTF-16 now (T012). |
| Notes off the 1/32 grid and overlapping notes are changed by the writer, so F1 is below 1 for such songs. | medium | The scenario names the grid; MG-2117 lists the rest. |
| The code was written before this specification. | medium | Found when the order of the steps was looked at. Every requirement was compared with the code in this pass. |

Tried by hand on 2026-12-13 with the built command line: 14 files written for this. A part with an upbeat, a tie over a bar line, a lyric, a grace note and a repeat, beside a transposing clarinet in triplets: every start, length and
pitch in the song was right, and the four kinds that are not read were named with bar and part. Eleven bad files were refused with a reason, among them an external entity; the UTF-16 one had the wrong reason. The tests were not run.

Coverage 5 of 5 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
