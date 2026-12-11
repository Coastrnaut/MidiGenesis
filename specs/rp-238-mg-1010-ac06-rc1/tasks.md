# Tasks: MG-1010 AC06 RC1 cost-baseline receipt, post-X06 (RP-238)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-238-mg-1010-ac06-rc1/`
**Tests**: none requested; quickstart checks are the tests.
**Rules for every task**: outcome blind until X06 (no spend ledger, cells file, lane-log result field, MidiGenesis-out
content, rulings-2026-12-10.md, run output or holdout path); no money, provider call, key, build or binary; no commit
(the research lead commits); no edit to frozen, registered or lead-owned files.
F = `docs/lab/research-review-audit/after-t6/rp238-rc1-cost-receipt.md`.

## Phase 1: Setup

- [X] T001 Create F with header (date EST, feature id, ledger acceptance verbatim, R8F06-AC06 text in words with its source and line, steer §5 item 6, predecessors X06 and RP-192, outcome-blind statement, fixed-part rule) in `docs/lab/research-review-audit/after-t6/rp238-rc1-cost-receipt.md`

## Phase 2: Foundational

- [X] T002 Write the Definitions section of F (RC1 entry, frozen build, P-line value, optimised-build value, billed, booked, attempt, retry, success, released file, never pooled, non-writer PASS) matching spec §Terms

## Phase 3: User Story 1 - Layout and rules fixed before X06 (P1)

**Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Write the Sources section of F: source kinds (provider export, spend ledger, attempt summary, price table for estimates only), each cited by path and sha256; "billed only from a provider export, otherwise uncertain"
- [X] T004 [US1] Write the Exclusions section of F: P1-a, P1-b, P2, P3, P5 and the optimised reserve build excluded by build id; rows not RC1 in RP-192 excluded; unknown build id gives "build unknown, not filled"
- [X] T005 [US1] Write the Figure rules of F: USD at source precision ("6 decimals for micro-USD sources"), median rule, per-attempt and per-success figures, zero-token refusals, shared-key periods, key-switch reruns, never pooled
- [X] T006 [US1] Write the empty per-entry table (entry id, build id, attempts, retries, successes, billed per attempt count/min/median/max, billed per success, booked worst-case, booked reconciled, billed minus reconciled, estimate, sources, notes), the Review section and the deviation-note slot in F
- [ ] T007 [US1] Record F's commit sha in F and status.md once the research lead commits it (blocked: research lead commit)

## Phase 4: User Story 2 - Filled receipt after X06 (P2)

**Independent test**: quickstart steps 3-4.

- [ ] T008 [US2] Fill the row list from RP-192's closeout record (blocked: RP-192)
- [ ] T009 [US2] Fill every figure from released files with path and sha256 (blocked: X06, per-entry release)
- [ ] T010 [US2] Non-writer review: re-read each figure from its file and hash; record PASS or the failing rows (blocked: T009)

## Phase 5: Polish

- [X] T011 Write `specs/rp-238-mg-1010-ac06-rc1/status.md` (files, tasks done and blocked, checklist counts)
- [X] T012 Run the quickstart steps that apply before X06 (steps 1, 2, 5)

## Dependencies

T001 -> T002 -> US1 tasks (same file F, in sequence) -> T011, T012. T007 waits on the research lead. US2: T008 -> T009 -> T010, after RP-192 and X06.

## Parallel opportunities

None now (one file).

## Implementation strategy

MVP = US1 now (rules fixed before any figure is seen); US2 after X06.
