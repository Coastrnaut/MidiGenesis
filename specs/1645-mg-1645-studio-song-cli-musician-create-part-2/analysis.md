# Analysis: A length in time, a flag for every brief field, and notes that count in the metre

Read-only check of spec, plan and tasks on 2026-12-13.

| Requirement | Tasks |
|---|---|
| FR-001 | T005, T006 |
| FR-002 | T005, T006 |
| FR-003 | T003, T004, T006 |
| FR-004 | T001, T003 |
| FR-005 | T001, T003 |
| FR-006 | T005, T007 |
| FR-007 | T002, T007 |
| FR-008 | T005, T007 |
| FR-009 | T005, T007 |

| Finding | Severity | Result |
|---|---|---|
| Engines outside the four families keep their own counting | medium | Named in the assumptions as a follow-up; not hidden. |
| Profiles and prompts in 6/8 keep the old counting | medium | Changing stored songs is an owner decision; named in the assumptions. |

Coverage 9 of 9 requirements. No constitution conflict. No open critical finding.

## Second analysis (2026-12-13, this feature alone)

| Finding | Severity | Result |
|---|---|---|
| FR-006 asked for a failing test; a missing flag stops the build earlier | low | Wording of FR-006 corrected. |
| `--instruments` with `--strategy` and the refusal of an artist had no check | medium | Both added to the command test. |

Every requirement has a task. No constitution conflict. No open critical finding.

Checked again after the code was written (2026-12-13).

Converge: no note that is made for an existing song is left without its counting; an MGL plan does not carry it (Assumptions). Tried by hand: songs in 4/4, 3/4, 5/4, 6/4, 3/8, 7/8, 6/8, 9/8 and 12/8 without `--beats` are byte for byte those of the program before this feature (147 pairs). With `--beats dotted` every clap of house is on the second beat, also in bars made later by a pipeline. Found and fixed: the length line printed "asked for 9e+01"; it now repeats what was typed.
The automated tests are written and compiled, not run.

Older ticks read again: "No implementation details leak into specification" did not hold, because FR-006 spoke of the build. The requirement now says what must not happen; the plan says how. The other ticks are confirmed.
