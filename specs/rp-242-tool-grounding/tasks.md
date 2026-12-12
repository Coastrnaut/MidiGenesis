# Tasks: Tool grounding and plan-only versus tool-use (RP-242 -> RP-340, RP-341, RP-342)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-242-tool-grounding/`
**Tests**: none requested; checks are the document checks of quickstart.md.
Each task names the child it serves. Outputs: `docs/lab/paper/findings/RP-242-outcomes.tsv` (off main),
`docs/lab/paper/rules/RP-242-tool-grounding.md` (to main), files in this folder.

## Phase 1: Setup

- [X] T001 [all] Confirm the 40 row_keys and their order in docs/lab/paper/findings/RP-242.tsv and the row-to-child map of Plan §Child mapping

## Phase 2: Foundational

- [X] T002 [RP-340] Keep the tool-call counts per folder in specs/rp-242-tool-grounding/research.md §D1 (per folder only, "never pooled", labelled unregistered descriptive; copies counted once)

## Phase 3: User Story 2 - tool-call counts (P1)

- [X] T003 [US2] [RP-340] Re-read MG-375 (git show 0e72a728d~1:docs/lab/paper/baseline.md:157-161) and the T1 report (docs/lab/research-review-audit/t1-report.md:27-28) against the counts; record in research.md §D2
- [X] T004 [US2] [RP-341] Re-read RQ05 (docs/lab/paper/preregistration.json:62) and the diagnosis-tool observation (docs/lab/paper/manuscript.md:906-907); record in research.md §D3

## Phase 4: User Story 3 - study design (P2)

- [X] T005 [P] [US3] [RP-341] Write specs/rp-242-tool-grounding/study-design.md Part A: wrong-fact tool study (arms no tools / supplied facts / tool calls, planted wrong facts, answer key, analysis by offered arm, tool-call share beside each result, budget-matched turns, no spend without an owner cap)
- [X] T006 [US3] [RP-342] Add study-design.md Part B: trace-coding plan (stage and role codes, two labellers, agreement, codes checked against planted causes, replay from the causing step)

## Phase 5: User Story 1 - one outcome per row (P1)

- [X] T007 [US1] [RP-340, RP-341, RP-342] Write rows 1-25 of docs/lab/paper/findings/RP-242-outcomes.tsv (header `row_key	outcome	evidence	note`; outcome in {closed, proposed, reopened, owner}); commit
- [X] T008 [US1] [RP-341, dropped rows] Write rows 26-40 of the outcomes file; commit

## Phase 6: User Story 4 - rules on main (P2)

- [X] T009 [US4] [RP-340, RP-341, RP-342] Write docs/lab/paper/rules/RP-242-tool-grounding.md (5-25 rules with Why and From, Checklist items, Prompt guidance; under 8 KB)

## Phase 7: Polish

- [X] T010 [all] Run the quickstart.md document checks and fix any failure
- [X] T011 [all] Write specs/rp-242-tool-grounding/status.md (counts, proposed asks, owner questions, rules file path and rule count, proposed child statuses, last commit)

## Dependencies

T001 -> T002 -> T003, T004 -> T007 -> T008 -> T009 -> T010 -> T011. T005 and T006 can run beside T003-T004.

## Implementation strategy

MVP is US1 (all 40 rows judged). US2 is already drafted in research.md; US3 and US4 follow.

## Phase 8: Convergence

- [ ] T012 [all] Write the last commit sha and the per-child outcome against each acceptance line into specs/rp-242-tool-grounding/status.md per FR-008, FR-013 (partial)
