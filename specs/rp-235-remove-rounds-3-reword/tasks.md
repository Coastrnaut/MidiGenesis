# Tasks: Remove rounds 3 - reword live text (RP-235)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-235-remove-rounds-3-reword/`

## Phase 1: Setup

- [X] T001 Group the RP-233 live text rows (`out/rp-233/inventory.tsv`) by RP-189 owner, class and code readers into W1-W6 and write the table into `specs/rp-235-remove-rounds-3-reword/plan.md`

## Phase 2: User Story 1 - First wave done and recorded (P1)

- [X] T002 [US1] Run RP-195 (all eight skills; `specs/rp-195-living-doc-terminology-backlog/`) as W1
- [X] T003 [US1] Confirm `docs/lab/research-review-audit/rp-235/wave-1-record.md` accounts for every W1 file, including the RP-223 wave-1 targets released at 781a01667

## Phase 3: User Story 2 - Remaining waves planned (P1)

- [X] T004 [US2] Check the plan's wave rows add up to 17,157 rows and 213 files (quickstart step 2)
- [X] T005 [US2] Name the engineering item for W2 (B27), W4 (B29), W5 (engineering's change) and the RP-234 prerequisite for W3 in `specs/rp-235-remove-rounds-3-reword/plan.md`

## Phase 4: User Story 3 - Zero live matches at the end (P2)

- [X] T006 [US3] Record in `specs/rp-235-remove-rounds-3-reword/status.md` that SC-004 waits on B27 and waves W2-W6 (blocked, not run tonight)

## Phase 5: Polish

- [X] T007 Write `specs/rp-235-remove-rounds-3-reword/status.md` (status in progress; ledger row stays pending)

## Dependencies

T001 -> T002 -> T003; T004, T005 after T001; T006, T007 last. MVP: Phase 2.

## Phase 6: Convergence

- [ ] T008 Run W2 (research files read by code) with its record `docs/lab/research-review-audit/rp-235/wave-2-record.md`, paired with engineering B27 in one gated change per SC-004 (partial; blocked: B27 has no MG id)
- [ ] T009 Run W3 (research data and generated files) after RP-234 renames, record `wave-3-record.md`, per SC-004 (partial; blocked: RP-234 waits on B26)
- [ ] T010 Run W4 (research Python, byte-identical fixture outputs) with B29 or the C++ port, record `wave-4-record.md`, per FR-004 and SC-004 (partial; blocked: B29)
- [ ] T011 Hand W5 to engineering and W6 (shared README) to engineering's agreement; confirm B27 reports 0 live matches outside the allow-list per SC-004 (partial; blocked: B27)
