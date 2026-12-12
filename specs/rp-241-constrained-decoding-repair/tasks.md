# Tasks: Constrained decoding, validation feedback and repair loops (RP-241 -> RP-336..339)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder.
**Tests**: none requested; quickstart.md gives the checks.
Outcomes file: `docs/lab/paper/findings/RP-241-outcomes.tsv` (O). Rules file:
`docs/lab/paper/rules/RP-241-constrained-decoding-repair.md` (R). Row numbers are data lines of
`docs/lab/paper/findings/RP-241.tsv`.

Row-to-child map (from the child `findings` lists in the ledger on main):
- RP-336: rows 3, 4, 8, 9, 12, 15, 17 (7 rows)
- RP-337: rows 2, 7, 10, 11, 13, 14, 16, 18, 23, 24, 31, 32, 33, 34, 36 (15 rows)
- RP-338: rows 1, 5, 6, 19, 20, 21, 22, 27, 28, 29, 30, 35, 37 (13 rows)
- RP-339: rows 38, 39, 42 (3 rows)
- dropped by the split (child `-`): rows 25, 26, 40, 41, 43 (5 rows)

## Phase 1: Setup

- [X] T001 Create O with the header `row_key	outcome	evidence	note` (data-model.md "Outcome line") in docs/lab/paper/findings/RP-241-outcomes.tsv

## Phase 2: Foundational

- [X] T002 Confirm the evidence notes in specs/rp-241-constrained-decoding-repair/research.md cover every child's question; add the missing reads (b85r6 part-3, mgl-diagnostic-quality.md, MG-682/782 states) to research.md

## Phase 3: User Story 1 - every row has one outcome (P1)

Goal: 43 lines in O, same keys and order. Independent test: quickstart.md steps 1-4.

- [X] T003 [US1] RP-338 and RP-337: write rows 1-25 of O in table order (note starts with the child id; "outcome" one of `closed` | `proposed` | `reopened` | `owner`), then commit in docs/lab/paper/findings/RP-241-outcomes.tsv
- [X] T004 [US1] RP-336, RP-337, RP-338, RP-339 and dropped rows: write rows 26-43 of O, then commit in docs/lab/paper/findings/RP-241-outcomes.tsv
- [X] T005 [US1] Run quickstart.md steps 1-4 on docs/lab/paper/findings/RP-241-outcomes.tsv and fix any line that fails

## Phase 4: User Story 2 - status for the lead (P2)

Goal: counts, asks, owner questions, rules path and count, last commit. Independent test: quickstart.md step 6.

- [X] T006 [US2] RP-336..339: write the rules file (5-25 rules with Why and From, Checklist items, Prompt guidance, under 8 KB) in docs/lab/paper/rules/RP-241-constrained-decoding-repair.md
- [X] T007 [US2] RP-336..339: write status.md with outcome counts, one line per proposed ask, owner questions, per-child verdict and proposed status, rules path and rule count in specs/rp-241-constrained-decoding-repair/status.md

## Phase 5: User Story 3 - answer to the research question (P3)

- [X] T008 [US3] RP-336, RP-337, RP-338: add an "Answer" section citing one recorded result or file per arm (constrained decoding, validator repair, self-critique, random search) or "no recorded result" in specs/rp-241-constrained-decoding-repair/status.md

## Phase 6: Polish

- [X] T009 Run quickstart.md steps 5-6, fill the last-commit line, commit locally on research/rp-241 (no push: coordinator rule 12-12) in specs/rp-241-constrained-decoding-repair/status.md

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009. US2 and US3 read US1's outcomes. No task is
parallel: all write to the same few files in order.

## Implementation strategy

MVP is US1 (the outcomes file). US2 and US3 follow in the same session.

## Phase 7: Convergence

- [X] T010 Replace the placeholder "Last commit" line with the sha of the last outcomes/rules commit and add the per-child converge report in specs/rp-241-constrained-decoding-repair/status.md per FR-007, FR-013 (partial)
