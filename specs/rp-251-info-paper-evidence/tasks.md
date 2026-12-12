# Tasks: RP-251 information-only findings (children RP-495..RP-500)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/outcomes-format.md, quickstart.md
**Tests**: none requested; validation is quickstart.md.

## Phase 1: Setup

- [ ] T001 Read the six child entries (question, acceptance, findings) from main's docs/lab/paper/ledger.json, read-only, and confirm the rescope in specs/rp-251-info-paper-evidence/spec.md

## Phase 2: Foundational

- [ ] T002 Confirm the revision rule (paper text at research/paper HEAD, code at main) and that X1-X8 raw results are checked through docs/lab/paper/adversarial-review.md match rows (research.md)

## Phase 3: User Story 1 - one outcome per child (P1)

**Goal**: each child has an outcome with evidence. **Independent test**: quickstart.md step 1-2.

- [ ] T003 [P] [US1] RP-495: check X4 80/80 per class and the untested cases in docs/lab/paper/experiments.md (X4 section), docs/lab/paper/argument-nodes/C04.md and C07.md, and the adversarial review row
- [ ] T004 [P] [US1] RP-496: check X5 21/44 (19/20, 2/24) and 2,521 drops in docs/lab/paper/experiments.md and argument-nodes/C08.md; X8 181/183 and 8 drops in docs/lab/paper/exp/x8-results.md
- [ ] T005 [P] [US1] RP-497: check X7 median 8 of 10, 0.68 vs 0.70 (P 0.15) and fixed weights in docs/lab/paper/experiments.md and argument-nodes/C14.md
- [ ] T006 [P] [US1] RP-498: check X3 density rho 0.88-0.89 (post hoc 0.97-0.98) and energy 0 of 6 in docs/lab/paper/experiments.md and argument-nodes/C16.md, C03.md
- [ ] T007 [P] [US1] RP-499: check X6 per-metric rows with n of 24 in docs/lab/paper/experiments.md (X6 table) and the adversarial review Table 6 row
- [ ] T008 [P] [US1] RP-500: check X1 72/72, 60/60 and the one-machine limit in docs/lab/paper/experiments.md, manuscript.md and argument-nodes/C20.md
- [ ] T009 [US1] Write docs/lab/paper/findings/RP-251-outcomes.tsv: header `row_key	outcome	evidence	note`, one line per child, row_key `<child>:<finding key>`, outcome in {closed, proposed, reopened, owner}

## Phase 4: User Story 2 - asks and statuses (P2)

- [ ] T010 [US2] List any proposed asks and the proposed ledger status for each of RP-495..RP-500 in specs/rp-251-info-paper-evidence/status.md

## Phase 5: User Story 3 - rules file (P3)

- [ ] T011 [US3] Write docs/lab/paper/rules/RP-251-info-paper-evidence.md: 3-10 rules with Why and From (child ids), Checklist items, Prompt guidance, under 8 KB

## Phase 6: Polish

- [ ] T012 Run quickstart.md checks (child coverage, outcome values, rules size) and record the last commit in status.md

## Dependencies

T001 -> T002 -> T003..T008 (parallel) -> T009 -> T010, T011 -> T012.

## Implementation strategy

MVP is US1 (outcomes for all six children). Commit after T009, T011 and T012.
