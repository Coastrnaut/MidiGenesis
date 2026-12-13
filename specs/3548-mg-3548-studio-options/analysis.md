# Analysis: No studio option is dropped

The documents of this feature were first written by script in one pass, and checked again on 2026-12-13 against the program, the test and the built command line.

| Requirement | Tasks |
|---|---|
| FR-001 | T002, T003, T015 |
| FR-002 | T004, T005 |
| FR-003 | T004, T005 |
| FR-004 | T004, T005 |
| FR-005 | T001 |
| FR-006 | T011, T012 |
| FR-007 | T010, T012 |

| Finding | Severity | Result |
|---|---|---|
| FR-006 and FR-007 were added later without an acceptance scenario and without a row in this table. | medium | Scenarios 3 and 4 of User Story 2, rows above. |
| What counts when an option for one value is given twice was not written down. | medium | The last one counts, as the program does; now an edge case. |
| No test showed that a passed option has an effect; the test stopped at the parameter. | medium | T015, for `bench run`. |
| FR-007 was also built for `mgl` and `judge`, but the text named only studio commands. | low | FR-007 names them. |
| `studio do` is left out of the comparison with `--params`, and the spec did not say so. | low | Edge case. |
| The quickstart asked for 1 iteration; the command takes at least 2. | low | Corrected. |

Tried by hand on 2026-12-13: a misspelled option, an option with `=VALUE`, `bench run` with 3 iterations. They behave as the scenarios say. The order by `--profile-file` was not tried by hand, because it
needs an album; `studio_album_export_check` covers it (a rising profile, one that never fits, a damaged file, and both options together). The tests were not run.

Coverage 7 of 7 requirements. No constitution conflict. No open finding.

Which test covers which half of a requirement: [amendments/001.md](amendments/001.md).
