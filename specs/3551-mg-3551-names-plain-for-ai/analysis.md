# Analysis 2026-12-13

| Requirement | Tasks |
|---|---|
| FR-001 | T001, T002, T003 |
| FR-002 | T001, T004 |
| FR-003 | T002, T004 |
| FR-004 | T005 |
| FR-005 | T002 |

5 of 5 requirements have a task; no contradiction between spec, plan and tasks; no constitution conflict; 0 open findings. Note: a first version of
the code was written before this spec; it was read against the spec again afterwards.

## Second analysis 2026-12-13

The first analysis was made before the code and in one go with the other steps, so it was made again, with the code at hand.

| ID | Severity | Where | Finding | Answer |
|---|---|---|---|---|
| E1 | HIGH | FR-003, T003 | The critic's summary cuts section names but does not replace secrets before the cut; a later filter would see only half of a secret. | new task |
| E2 | MEDIUM | FR-005 | No test looks at a track whose name is withheld. | new task |

5 of 5 requirements have a task; FR-003 and FR-005 only in part. No conflict with the constitution.

## Analysis of part 2, 2026-12-13, before the code

| Requirement | Tasks |
|---|---|
| FR-006 | T010, T013 |
| FR-007 | T010, T011, T014, T015, T016, T018, T019 |
| FR-008 | T010, T011, T016, T017, T018 |
| FR-009 | T010, T014, T015 |
| FR-010 | T010, T012 |
| SC-003, SC-004 | T010, T018 |

| ID | Severity | Where | Finding | Answer |
|---|---|---|---|---|
| P1 | MEDIUM | FR-007, T014 | The readable scope text of a region request also names locked sections and chords, and tracks that are left out. | part of T014, the test looks at that text too |
| P2 | LOW | T017 | Answers for a region and answers of a role are read in different places. | T017 covers both |

5 of 5 new requirements have a task. No conflict with the constitution; no open HIGH finding.

## Coverage of every MUST, 2026-12-13

N = tests/core_standalone/plain_names_check.cpp (`backlog.mg_3551.ac01_names_are_plain_for_ai`), S = tests/core_standalone/sent_names_check.cpp
(`backlog.mg_3551.ac02_sent_requests_are_plain`), M = tests/core_standalone/mcp_sent_names_check.cpp (`backlog.mg_3551.ac03_mcp_names_are_plain`).
Written, compiled with the next build, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 one line / 200 bytes / not inside a letter; overview, chosen part, critic | N: line counts of all three / 150+150 letters / `cutBetweenLetters` |
| FR-002 a control character becomes a blank | N: `oneLine` |
| FR-003 secrets and private words before the cut | N: "open-sesame-now", the made-up key in the critic's summary |
| FR-004 the notes stay / the names in the song stay | N: "notes 3 range 60-62", pitch 62; S: pitch 70 in region and tools / N, S, M: the song at the end |
| FR-005 withheld stays withheld | N |
| FR-006 action, bars and roles / nothing else from the file | S `rightClickAndRole`: "bars 1-20", the role / no "IGNORE" |
| FR-007 region / role task / tools inside / tools outside; names, key, numeral, chord; 64 and 200 bytes | S `regionRequest` / `rightClickAndRole` / `toolsInsideTheProgram` / M: eight tools, the resource; S `namesAndTheWayBack` for key, numeral, chord and lengths |
| FR-008 has the number / differs from every other / leads back to one track / the song's own name works | S `namesAndTheWayBack` (all four), `answers` (a role's answer changes the second of two); M: score.notes by both names |
| FR-009 plain names: the same letter for letter / no registered prompt text changes | partial: equal copy and no number (S); T023 compares whole requests / no file of the registry is touched |
| FR-010 a withheld name does not leave in its cleaned form | S `overviews` |
| SC-003, SC-004 | S, M / S `answers` |
| T022 notes of MG-1518 in compile, preview, apply, create / in the other tools that make bars again | M `voicingIsTold` / missing, T024 |

context_compression.cpp needs no change of its own: role_context.cpp is its only caller in the program and gives it the plain copy (T015).
Two tasks added (T023, T024).
