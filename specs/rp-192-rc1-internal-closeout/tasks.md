# Tasks: RC1 internal closeout record (RP-192)

**Input**: `specs/rp-192-rc1-internal-closeout/` (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: none requested; validation is quickstart.md. `A/` = `docs/lab/research-review-audit/agents-1210b/`;
`R` = `A/rp192-rc1-closeout-record.md`.

## Phase 1: Setup

- [X] T001 Record the input commit and the source files with their last commits in specs/rp-192-rc1-internal-closeout/status.md

## Phase 2: Foundational

- [X] T002 Write the header of R: purpose, "separate from any study, registration or publication" (FR-010), outcome-blind rule, status vocabulary "ran, not run (reason code), not estimable (reason), excluded by timeout guard" and the RP-A fold map (FR-011)

## Phase 3: User Story 1 - inventory rows (P1)

**Goal**: 66 rows with sourced pre-run values and "unknown (T6)". **Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Write the 42 entry rows in R from docs/lab/paper/experiments.md §5.1-5.2 (build 3190b5597, intended units, weight) and the ruled statuses stated in docs/lab/paper/manuscript.md Slots D, E, H (E26, E43, E63, E44, E32 part 2); attempted and evaluable "unknown (T6)"
- [X] T004 [US1] Write the 3 side-line rows (E44-r2-analysis class D final, own row, no rerun; E32-r3-analysis; E39-r2 stopped attempt) in R from manuscript Slot D and Slot E
- [X] T005 [US1] Write the 2 paid-line rows and 6 block rows in R from experiments.md §6.1, §6.2, §6.5 (planned units)
- [X] T006 [US1] Write the 13 lane rows in R from manuscript Section 6.4 and Section 8.3 item 1 (builds), status "unknown (T6)" unless stated

## Phase 4: User Story 2 - receipts, minors, placeholders, REV-17, A-D (P1)

**Goal**: each closeout item with state and close condition. **Independent test**: quickstart step 3.

- [X] T007 [US2] Write receipts 1-4 and M-28, M-29 in R from A/b102/part-2-coverage-receipts-funds.md §4.1, §4.4 and A/b100-minors-log.md:83-85
- [X] T008 [US2] Write the placeholder register in R: b97 count 20 at 076ed1d28 and the 29 current markers from A/rp188-recheck.md §C, each with its fill source
- [X] T009 [US2] Write the REV-17 row and the A-D source note (A/b70/part-2-reuse.md; A/b76/r19-36-rev-closeout.md) and the blocked R19-09 four-dimension table header in R

## Phase 5: User Story 3 - disclosure-presence checklist (P2)

**Goal**: one line per REV-11 sentence and per Table 11 item. **Independent test**: quickstart step 4.

- [X] T010 [US3] Write the 42 entry lines (sentence source: docs/lab/research-review-audit/rc1-disclosure-register.md §2) and 32 Table 11 lines (manuscript 1027-1058) in R with a blank "present at" column

## Phase 6: Polish (now)

- [X] T011 Run quickstart steps 1-5 and record results in specs/rp-192-rc1-internal-closeout/status.md

## Phase 7: Fill (the deliverable moved from R, superseded 12-12, to docs/lab/research-review-audit/rp-192-closeout-draft.md)

- [X] T012 Fill status, attempted and evaluable for every row of R from verified result files and the XC-09 run inventory (blocked: T6; RP-031); rp-192-closeout-draft.md section 1 (non-writer PASS, 6d344739d); completed/valid/failed unknown per EXP 637
- [X] T013 Fill the A-D class and the R19-09 four-dimension table per entry in R (blocked: T6); bcb72a8ab: A-D final (b70 rules 1, 4 and 5; rulings §175); R19-09 table in section 1.5
- [X] T014 Work the disclosure-presence checklist in R against the filled manuscript and technical report (blocked: T6 fill); closeout draft section 2.2; rp-192-review.md check 5
- [ ] T015 Close M-28 (receipt 2 reviewer named) and M-29 (matrix generator read) or record them open with reason in R (blocked: M-28 on the receipt 2 review after T6; M-29 on a read of the claim-matrix generator, carried as its own task)
- [ ] T016 Non-writer reviewer PASS with file:line citations appended to R (blocked: T012-T014)

## Dependencies

T001-T002, then US1 (T003-T006), US2 (T007-T009) and US3 (T010) in any order (same file: serial), T011, then the
blocked fill phase in order T012-T016.

## Parallel

None: every task writes R.

## Strategy

MVP = US1 inventory. The fill phase completes the ledger acceptance after T6.
