# Tasks: MG-569 Owner walkthrough protocol

**Input**: `specs/569-mg-569-owner-walkthrough-protocol/` (spec, plan, research, data-model, quickstart). Tests are
required (constitution V): the checker and its self-test come first.

## Phase 1: Setup

- [X] T001 Bind the feature (`python -I scripts/speckit_feature.py MG-569`) and confirm the referenced files exist: `docs/round3/evaluation/protocol.md`, `docs/round3/evaluation/keyboard-journey.md`, `docs/round3/evaluation/accessibility-review.md`, `docs/guides/owner-validation.md`, `scripts/owner/gpu-console-check.ps1`, `scripts/owner/hyperv-clean-vm.ps1`, `scripts/owner/midi-device-check.ps1`

## Phase 2: Foundational (test-first)

- [X] T002 Write `scripts/owner_walkthrough_check.py` (sections, item IDs AU/US/AC/HW, references exist, status rule "pending / not performed (reason) / performed (see records/<file>)", feedback rows "Date YYYY-MM-DD" and "Source records/<file> or owner message YYYY-MM-DD", forbidden wording, e-mail and profile paths, guide back-link) with `--self-test`
- [X] T003 Register CTest `governance.owner_walkthrough` and `governance.owner_walkthrough_negative` in `tests/CMakeLists.txt`
- [X] T004 Red phase: run the checker before the document exists; save `.autonomy/evidence/MG-569/red-phase.log`

## Phase 3: User Story 1 - One concise checklist (P1)

**Independent test**: the checker passes; every item has ID, action, write-down, an existing reference and a status.

- [X] T005 [US1] Write `docs/round3/evaluation/owner-walkthrough.md`: Status, Before you start, Part A AU1..AU5, Part B US1..US6 (W1..W6), Part C AC1..AC4 (KB1, NR1..NR5, HC1..HC3, FP1), Part D HW1..HW3 (owner scripts), with time estimates

## Phase 4: User Story 2 - Pending labels and owner feedback (P1)

**Independent test**: all items pending; feedback section holds the no-feedback sentence; planted defects are caught.

- [X] T006 [US2] Add Record form, Owner feedback (empty-state sentence and table format), Forbidden claims and Evidence status sections in `docs/round3/evaluation/owner-walkthrough.md`

## Phase 5: User Story 3 - Links without duplication (P2)

- [X] T007 [P] [US3] Add a pointer paragraph to `docs/guides/owner-validation.md`; link from `docs/round3/evaluation/protocol.md` (W8 and owner decisions) and `docs/round3/evaluation/records/README.md` (AU/US/AC/HW naming)

Implementation note: the pointer paragraph in `docs/guides/owner-validation.md` was reverted because the file is
MG-299 real-validation evidence pinned by a ledger digest (`governance.final_reconcile` failed); the checker now
requires Part D to link to the guide instead.

## Phase 6: Polish

- [X] T008 Run the checker, its self-test, `governance.owner_scripts`, `governance.evaluation_protocol*` and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; save logs and `.autonomy/evidence/MG-569/README.md`; commit

## Dependencies

T001 → T002/T003 → T004 → T005 → T006 → T007 → T008.

## Implementation strategy

US1 + US2 make the acceptance; US3 removes duplication risk.
