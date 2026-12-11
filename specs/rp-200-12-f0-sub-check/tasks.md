---
description: "Tasks for RP-200 research review of the 12 F0 sub-check receipts"
---

# Tasks: Research review of the 12 F0 sub-check receipts (RP-200)

**Input**: `specs/rp-200-12-f0-sub-check/` (spec.md, plan.md, research.md, data-model.md, contracts/review-table.md, quickstart.md)
**Tests**: none requested; validation is quickstart.md. Doc-only: no builds, binaries, sends.
**F** = `docs/lab/research-review-audit/rp-200/f0-receipt-review.md`

Blocked tasks name the missing input in brackets. The table writer never ticks a verdict task (FR-005).

## Phase 1: Setup

- [X] T001 Create folder `docs/lab/research-review-audit/rp-200/` and the header block of F (title, inputs with commits b103 6470ba5b5, design v6.5 f8ed5578f, steer 844e3741f; outcome-blind statement; writer role "table writer, not a reviewer")

## Phase 2: Foundational

- [X] T002 Write the row-1..12 table skeleton in F with the exact header of contracts/review-table.md and the "Row 13 (outside the 12)" section

## Phase 3: User Story 1 - review table (P1) MVP

Goal: 12 rows + row 13 with rule text, expected value, source, predecessors, reported state; every verdict OPEN.
Independent test: quickstart.md steps 1, 3, 4.

- [X] T003 [US1] Fill rows 1-4 in F (census; context injection; P+/GEN parity; N = 3 final turn): rule text and expected value from b103 §4.3 and design v6.5 §21 items 1-4/§25, including run conditions "exact candidate binary, zero sends, mock provider" where §21 requires them; reported state FAIL; predecessors MG-1145..1147 (1, 2), MG-1133 (3), MG-1101/1133 (4)
- [X] T004 [US1] Fill rows 5-8 in F (MG-1101 conformance; song cap U; pair reservation 2U; uncertain hold): reported state BLOCKED-UNKNOWN (5, 8), FAIL (6, 7); predecessors MG-1101 + probe, MG-1127, MG-1150/1151, MG-1079; row 5 names the owner-authorised probe as an owner action
- [X] T005 [US1] Fill rows 9-12 in F (tokenizer bound; Q10 sidecar + NE5'; Q11 window outcome; halt whole song): reported state BLOCKED-UNKNOWN (9), FAIL (10-12); predecessors MG-1153, MG-1148/1149 + MG-1134, MG-1134, MG-1134 AC H1-H5
- [X] T006 [US1] Fill row 13 in F: MG-1096 pop milestone, reported state FAIL, predecessors 1056, 1066, 1073, 1060, 1041, 1077, 1092, 1045; receipt = ledger pass record from a gate (gate id, manifest path)
- [X] T007 [US1] Set every Verdict cell to OPEN with missing piece "receipt absent" and every Reviewer cell to "to be done by a non-writer reviewer"; add reviewer roles per research.md R4

## Phase 4: User Story 2 - non-writer review of landed receipts (P2) [BLOCKED]

Goal: each row closed only by a committed receipt and a non-writer PASS/FAIL. Independent test: quickstart.md steps 2, 7.

- [ ] T008 [US2] Review row 1 receipt (census JSON) in F [blocked: MG-1145..1147 receipt; non-writer reviewer EL/RT + Q9R]
- [ ] T009 [US2] Review row 2 receipt (adapter context test log) in F [blocked: MG-1145..1147 receipt; non-writer reviewer]
- [ ] T010 [US2] Review row 3 receipt (MG-1133 ctest log, spy counts) in F [blocked: MG-1133 receipt; non-writer reviewer]
- [ ] T011 [US2] Review row 4 receipt (never_ends gives exactly 3 sends) in F [blocked: MG-1101/1133 receipt; non-writer reviewer]
- [ ] T012 [US2] Review row 5 receipt (dated official contract + offline payload test, or owner probe receipt) in F [blocked: MG-1101 receipt; owner probe authorisation; non-writer reviewer]
- [ ] T013 [US2] Review row 6 receipt (MG-1127 ctest + wire.jsonl, cap exact and one micro short) in F [blocked: MG-1127 receipt; non-writer reviewer]
- [ ] T014 [US2] Review row 7 receipt (NE6' journal kill/crash/contention tests) in F [blocked: MG-1150/1151 receipt; non-writer reviewer]
- [ ] T015 [US2] Review row 8 receipt (MG-1079 journal hold, settle once, never resent) in F [blocked: MG-1079 receipt; non-writer reviewer]
- [ ] T016 [US2] Review row 9 receipt (offline tokenizer report, E >= billed every row) in F [blocked: MG-1153 receipt; non-writer reviewer]
- [ ] T017 [US2] Review row 10 receipt (checker report on 13 + 7 planted cases) in F [blocked: MG-1148/1149 + MG-1134 receipt; non-writer reviewer]
- [ ] T018 [US2] Review row 11 receipt (result.json negatives) in F [blocked: MG-1134 receipt; non-writer reviewer]
- [ ] T019 [US2] Review row 12 receipt (H1-H5 ctest, remaining windows not_attempted, Q = 0) in F [blocked: MG-1134 AC H1-H5 receipt; non-writer reviewer]
- [ ] T020 [US2] Review row 13 (MG-1096 ledger pass record) in F [blocked: MG-1096 recorded pass; non-writer reviewer]

## Phase 5: User Story 3 - counts and handoff (P3)

Goal: counts line and engineering handoff. Independent test: quickstart.md steps 4, 5.

- [X] T021 [P] [US3] Write the counts line and an empty review log section in F (`Counts: PASS 0 / FAIL 0 / OPEN 12 of 12; row 13: OPEN`)
- [X] T022 [P] [US3] Write `specs/rp-200-12-f0-sub-check/handoff-engineering.md`: per predecessor id, rows, receipt to deliver, expected value, reviewer role (all ids of the Predecessors column)

## Phase 6: Polish

- [X] T023 Run quickstart.md steps 1-6 and record results in `specs/rp-200-12-f0-sub-check/status.md`, including the FR-009/FR-010 check: inputs read = only the cited files (no cells file, MidiGenesis-out, rulings, RC1 results, holdout path), and 0 frozen or registration-listed files in the diff
- [ ] T024 Final counts for the ledger acceptance (12/12 PASS with receipt sha256 or OPEN with missing piece) recorded in status.md [blocked until T008-T020 complete]

## Dependencies

T001 -> T002 -> T003..T007 -> T021, T022 -> T023. T008-T020 each wait on their engineering receipt and a non-writer
reviewer; T024 waits on T008-T020. US2 depends on US1; US3 depends on US1 only.

## Parallel examples

T021 and T022 touch different files. T003-T005 touch the same file and run in order.

## Implementation strategy

MVP = US1 (the table with all verdicts OPEN) plus US3 handoff, so the lead knows which receipt closes which row. US2
proceeds row by row as receipts land.
