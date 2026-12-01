# Tasks: MG-431 Piano roll integration gate

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/gate-contract.md](contracts/gate-contract.md)
**Tests**: the feature is a test gate (constitution V).

## Phase 1: Setup

- [X] T001 Gate fixture helper (stressSong(431, 7000, 160) + 3/4 meter from bar index 80 + locked track + locked notes) inside tests/gui/test_layered_roll_gate.cpp

## Phase 2: Foundational (test first)

- [X] T002 Write tests/gui/test_layered_roll_gate.cpp slots keyboardOnlyEditsAreExactVersions, locksHoldOnEveryPath, compareAndAudition, stableColours, nativeCapture (FR-001..FR-009, SC-001..SC-005); run it and record the first run in .autonomy/evidence/MG-431/red-phase.log (expected failures are integration defects to fix in their features)

## Phase 3: User Story 1 - edit and recover (P1)

- [X] T003 [US1] Make keyboardOnlyEditsAreExactVersions pass: token sequence +1 per committed step, +0 for refusals, undo restores bytes, reopen reproduces token and bytes (fix defects where they live)

## Phase 4: User Story 2 - locks (P1)

- [X] T004 [US2] Make locksHoldOnEveryPath pass for at least 6 paths (mouse move, nudge, delete, velocity, paste into locked track, multi-track bulk, locked approval)

## Phase 5: User Story 3 - compare and audition (P2)

- [X] T005 [US3] Make compareAndAudition pass (preview read-only, approval one version, stale refused, audition channel through transport, playhead from the song transport)

## Phase 6: User Story 4 - colours, keyboard, native rendering (P2)

- [X] T006 [US4] Make stableColours pass (7 of 7 track colours by ID under reorder/hide)
- [X] T007 [US4] Native capture: run nativeCapture on the Windows platform plugin with MIDIGENESIS_GATE_CAPTURE and keep the PNG and its log line in .autonomy/evidence/MG-431/; owner interactive smoke recorded as owner-pending

## Phase 7: Polish

- [X] T008 Release build -j 16, targeted ctest (all layered_roll, pianoroll, document_workspace suites), core build + ctest; docs/round3/research/piano-roll-integration-gate.md; .autonomy/evidence/MG-431/verification.log

## Dependencies

T001-T002 first; T003-T006 in any order after T002; T007 after T003-T006.

## Real-validation (owner)

Interactive native visual and interaction smoke by a person (owner-pending).
