# Tasks: Reproduction tracks (RP-222, R19-11)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-222-reproduction-tracks/`
**Tests**: none requested; quickstart greps are the checks.
**Rules for every task**: outcome blind (no reproduction output, run folder, MidiGenesis-out content, cells file,
lane-log result field or rulings-2026-12-10.md); prune the holdout in any find/grep; 0 USD; no build, binary run,
token or commit; REV-13 and reproduction-rules.md not edited.
P = `docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md`.

## Phase 1: Setup

- [X] T001 Create P with header (date EST, RP-222 / R19-11, folds RP-H, cites RP-033, sources REV-13 and reproduction-rules.md, MG-1162 and MG-954, status "protocol, not run", outcome-blind statement, blockers X06 and MG-1162) in `docs/lab/research-review-audit/after-t6/rp-222-reproduction-tracks.md`

## Phase 2: Foundational

- [X] T002 Write the rules section in P: legs and commit (FR-002), origin labels (FR-004), outcome labels "exactly one of `exact` | `tolerance` | `unavailable`" (FR-005), consistency rule and `label conflict` (FR-006, FR-009), cited tolerances and causes (FR-007), step order and no pooling (FR-010), patched rule

## Phase 3: User Story 1 - Leg receipts fixed before any output (P1)

**Independent test**: quickstart steps 1-5.

- [X] T003 [US1] Write the leg table (leg, step, input set, expected origin label, gate to start) in P
- [X] T004 [US1] Write 7 empty receipts (`### Receipt <leg>`) with the 11 FR-003 fields in P
- [X] T005 [US1] Write asks (MG-1162 label for a leg with a failed entry; emitted field names; macOS host record) in `specs/rp-222-reproduction-tracks/handoff.md`
- [ ] T006 [US1] Record P's commit sha once the research lead commits P (blocked: research lead commit)

## Phase 4: User Story 2 - Fill receipts after X06 (P2)

- [ ] T007 [US2] Fill the W receipt from MG-1162's output and the W log; research review line (blocked: X06, MG-1162, T006)
- [ ] T008 [US2] Fill A-L1..A-L3 receipts after W is reviewed (blocked: T007)
- [ ] T009 [US2] Fill M-L1..M-L3 receipts after A-L3 is reviewed, with the independence check (blocked: T008)
- [ ] T010 [US2] Check every filled receipt against the consistency rule and list conflicts in P (blocked: T009)

## Phase 5: Polish

- [X] T011 Write `specs/rp-222-reproduction-tracks/status.md`
- [X] T012 Run quickstart steps 1-5 on P

## Dependencies

T001 → T002 → T003 → T004 → T005 → T011 → T012. T006 → T007 → T008 → T009 → T010.

## Implementation strategy

MVP = US1 drafted now (outcome blind); receipts after X06 and MG-1162, in REV-13 step order.
