# Tasks: P2 protocol check and key-5 release facts (RP-205, CR-25)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-205-p2-protocol-key-5/`
**Tests**: none requested; quickstart receipts are the checks.
**Rules for every task**: outcome-blind (no run folder, index, cells file, run-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; no build, binary, token, ctest, send, key or ledger action;
no edit to lead-owned or frozen files; no commit.

## Phase 1: Setup

- [X] T001 Create `docs/lab/research-review-audit/lanes/p2-check-key5-release.md` skeleton (title, date EST, sources, outcome-blind statement, Part A and Part B headings)

## Phase 2: Foundational

- [X] T002 Record the P2 protocol ref (path, commit c58e70a8d, blob sha256, order and batch sha256s; "must match main") in Part A §A1 of `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`

## Phase 3: User Story 1 - Research checks the P2 protocol against CR-25 (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write the alloc-row vs protocol difference table with quoted owner words and the "~18:40" vs 18:33:22 time discrepancy ("committed protocol governs") in §A2 of `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`
- [X] T004 [US1] Write the lane-rule table from the protocol text (FR-006) in §A3 of `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`
- [X] T005 [US1] Record driver, chain-wait, test script and `k5-p2-test.out` by path, sha256, mtime and summary line in §A4 of `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`
- [X] T006 [US1] Write the P2 GO table (protocol sha before first send; standing GO basis; passing no-send test; label) with verdicts in §A5 of `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`
- [X] T007 [US1] Write lead asks in `specs/rp-205-p2-protocol-key-5/handoff.md`
- [x] T008 [US1] Record that the protocol commit precedes P2's first send, from the lead's report, in §A5 of `docs/lab/research-review-audit/lanes/p2-check-key5-release.md` (blocked: lead's first-send report; P2 waits on P5 ENDED)

## Phase 4: User Story 2 - Research records the four key-5 release facts (P1)

**Independent test**: quickstart step 4.

- [X] T009 [US2] Write Part B: fact rows F1..F4 (b109 §4 wording; "released only with 4/4; sends before = 0"), reconciled definition, record time, frozen key-5 sends line and overall "not released" in `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`
- [ ] T010 [US2] Fill F1 (O, P5, P2 ENDED and reconciled; no process on the optimised stream) from the lead's reports in Part B (blocked: P5 and P2 ENDED and reconciliation lines)
- [ ] T011 [US2] Fill F2 (fence lift, one logged command, before/after lines) in Part B (blocked: lead's fence-lift report)
- [ ] T012 [US2] Fill F3 (key-5 totals of both ledgers side by side, no double count) in Part B (blocked: lead's report after the lanes end)
- [ ] T013 [US2] Fill F4 (frozen no-send dry run: key 5 selectable, run lock free) in Part B (blocked: lead's dry-run report)
- [ ] T014 [US2] Write the record time, the count of frozen key-5 sends before it (0) and "released" in Part B (blocked: T010-T013)

## Phase 5: Polish

- [X] T015 Write `specs/rp-205-p2-protocol-key-5/status.md`
- [X] T016 Run quickstart steps 1-3 and 5; hashes and counts match the record

## Dependencies

T001 → T002 → US1 (T003..T008) → US2 (T009 now; T010..T014 after the lanes end) → T015 → T016. RP-204 precedes
(P5's ENDED mark feeds F1). Parallel: none (one file).

## Implementation strategy

US1 now (P2 has not sent: it waits on P5's ENDED mark); Part B template now; facts filled only when reported.
