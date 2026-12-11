# Tasks: REAPER comparisons (RP-218)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-218-reaper-comparisons/`
**Tests**: none requested; quickstart greps are the checks.
**Rules for every task**: outcome blind (no run folder, MidiGenesis-out content, cells file, lane-log result field or
rulings-2026-12-10.md); prune the holdout in any find/grep; 0 USD; no install, purchase, build, token, binary run or
commit; no manual DAW step; no edit to frozen or registered files.
P = `docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`.

## Phase 1: Setup

- [X] T001 Create P with header (date EST, feature id, steer 844e3741f §3/§8 item 9, origin rows, status "protocol, not run", outcome-blind statement, blockers) in `docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`

## Phase 2: Foundational

- [X] T002 Write the rules section in P: tolerances (FR-011 "note events exact after ticks-per-quarter rescaling; bar-line seconds within 1 ms; time signatures exact"), outcome labels (`match`, `mismatch (cause)`, `export_not_host`, `not_run (reason)`), closed cause list, receipt fields, host-build separation (FR-013), version rule (FR-003)

## Phase 3: User Story 1 - Comparison list fixed before any run (P1)

**Independent test**: quickstart steps 1-3 and 5.

- [X] T003 [US1] Write the comparison table C1-C8 (id, origin row, compared fields, tolerance, receipt source MG id, blocker) in P
- [X] T004 [US1] Write the fixture table F01-F12 (id, event class, definition, E07 class or host-only case, hash slot) in P
- [X] T005 [US1] Write the empty Report section (list sha slot, fixture hash table, run-row table with 0 rows, "manual steps: {n}", "USD: {n}", wording limits of FR-009) in P
- [X] T006 [US1] Write lead and owner asks (MG-1156 receipt fields, operator, REAPER decision, derivative list) in `specs/rp-218-reaper-comparisons/handoff.md`
- [ ] T007 [US1] Record the list's commit sha in P's Report header once the research lead commits P (blocked: research lead commit)

## Phase 4: User Story 2 - Run from automated receipts (P2)

- [ ] T008 [US2] Write fixture files' sha256 into the Report before the first comparison (blocked: T6, MG-1156 fixture step, owner REAPER decision)
- [ ] T009 [US2] Fill run rows C1-C5, C8 on F01-F12 from receipts (blocked: T6, MG-1156, MG-1090, owner REAPER decision)
- [ ] T010 [US2] Fill C6 (blocked: MG-1157) and C7 (blocked: MG-1158) rows
- [ ] T011 [US2] Fill derivative tables per build and T2 cell (blocked: MIDI lane closed and the lead's hashed list)

## Phase 5: Polish

- [X] T012 Write `specs/rp-218-reaper-comparisons/status.md`
- [X] T013 Run quickstart steps 1-5 on P

## Dependencies

T001 → T002 → T003-T005 (same file, in sequence) → T006 → T012 → T013. T007 after the lead's commit. T008 → T009-T011.

## Implementation strategy

MVP = US1 now (protocol fixed, outcome blind); US2 after T6 and the engineering and owner blockers clear.

## Phase 6: Convergence

- [ ] T014 Fill the Report's wording check line (every sentence within §1 "Claims allowed"; removed sentences listed) after the run rows in `docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md` per FR-009 (partial; blocked: T009-T011)
