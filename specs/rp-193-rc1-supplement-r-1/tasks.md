# Tasks: RC1 supplement R-1..R-6 descriptive report (RP-193)

**Input**: `specs/rp-193-rc1-supplement-r-1/` (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: none requested; validation is quickstart.md. `R` =
`docs/lab/research-review-audit/agents-1210b/rp193-supplement-report.md`.

## Phase 1: Setup

- [X] T001 Record the input commit and source commits in specs/rp-193-rc1-supplement-r-1/status.md

## Phase 2: Foundational

- [X] T002 Write the header of R: scope (apart from RC1, XC-13), status "outcome-blind shell; verdicts after T6", the descriptive-only rule and the forbidden statement types (FR-005), and the label note (R-k = blocks)

## Phase 3: User Story 2 - protocol integrity (P1)

- [X] T003 [US2] Recompute and write in R the protocol sha256 at HEAD and at 943095e2f, the value recorded at fe52db931 (`docs/lab/paper/v2/rp031-stage1-commands.md:265`), the empty change log since 943095e2f, and the stage 2 text sha256 against EXP 684

## Phase 4: User Story 1 - checks per block (P1)

- [X] T004 [US1] Write the block table (R-1..R-6: arm, planned units, unit, planned USD) in R from experiments.md EXP 749-754 and protocol §3
- [X] T005 [US1] Write the fit-log table F1-F6 in R (definitions from rc1-supplement-block-checks.md lines 30-35, values "[T6]")
- [X] T006 [US1] Write the 105 check rows in R (per block: id, name, definition line 78-92 or 113-119, evidence item from block-checks §4 lines 134-145, verdict "[T6]", evidence "[T6]")

## Phase 5: User Story 3 - spend and wording (P1)

- [X] T007 [US3] Write the spend table in R (6 rows: planned from protocol §3 / F4, billed "[T6]", booked "[T6]", gap rule) plus the reserve row
- [X] T008 [US3] Screen R for pooled or inferential statements (method research.md R4) and write the count in R

## Phase 6: Polish (now)

- [X] T009 Run quickstart steps 1-5 and record the results in specs/rp-193-rc1-supplement-r-1/status.md

## Phase 7: Fill (blocked: T6 and RP-031)

- [ ] T010 Fill block status, fit log F1-F6 and the 105 verdicts in R from the lead's evidence and the block-checks Record section, each with a citation (blocked: T6; RP-031)
- [ ] T011 Fill billed and booked USD per block in R from wire logs and spend-total, with gaps labelled (blocked: T6; XC-08)
- [ ] T012 Re-run the wording screen on the filled R and get a non-writer read (blocked: T010-T011)

## Dependencies

T001-T002, then T003-T008 (one file: serial), T009; the fill phase T010-T012 after T6 and RP-031.

## Strategy

MVP = US1 check rows; US2 is provable now; US3's spend values wait for T6.
