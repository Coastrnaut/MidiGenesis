# Tasks: MG-541 Accessibility gate

**Input**: [spec.md](spec.md), [plan.md](plan.md)
**Tests**: required (test-first). Red phase in `.autonomy/evidence/MG-541/`.

## Phase 1: Setup

- [X] T001 Read the MG-529 naming exclusions (`tests/gui/test_accessible_naming.cpp`), the MG-532 cue audit (`include/midigenesis/timeline/cues.h`) and the MG-533 contrast audit (`src/gui/theme_palette.h`) to reuse their thresholds unchanged

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `tests/gui/test_accessibility_gate.cpp` (RUN_SERIAL; classic and studio2; traps, Space, naming, cues, contrast; summary lines) and register it in `tests/CMakeLists.txt`
- [X] T003 [P] Write `scripts/accessibility_claims_check.py` with `--self-test`; register `governance.accessibility_claims` and `governance.accessibility_claims_negative`
- [X] T004 Build and run both before the fix; save `.autonomy/evidence/MG-541/red-phase.log`

## Phase 3: User Story 1 - keyboard (P1)

- [X] T005 [US1] Add `src/gui/button_space_guard.{h,cpp}` and install it from `src/gui/mainwindow.cpp`; remove the Compose-page filter in `src/gui/simple_compose_page.{h,cpp}`
- [X] T006 [US1] Fix any keyboard trap the gate finds in its owning file

## Phase 4: User Story 2 - colour and names (P1)

- [X] T007 [US2] Fix any critical naming, cue or contrast finding in its owning file (none expected; record counts)

## Phase 5: User Story 3 - claims and report (P1)

- [X] T008 [US3] Fix any unsupported claim the checker finds; write `docs/round3/ux/accessibility-gate.md` (automated rows per shell with counts from the run, owner rows pending)
- [X] T009 [US3] Update `docs/round3/ux/keyboard.md` (Space on buttons) and MG-540 limitation L1 in `docs/round3/evaluation/accessibility-review.md`

## Phase 6: Polish and verification

- [X] T010 [P] Research note `docs/round3/research/mg-541-accessibility-gate.md`; sources (S785 if new) in register, sources.json, research-review; research checks
- [X] T011 Release build, targeted ctest and governance/docs/ux; Qt-free core build and core ctest; UX inventory regenerated if needed; logs and README in `.autonomy/evidence/MG-541/`

## Dependencies

T001 -> T002/T003 -> T004 -> T005..T007 -> T008/T009 -> T010/T011.

## Optional real validation (owner only)

- MG-540 NR1..NR5 and HC1..HC3, MG-315 A3..A6 and A8 (FastPass needs an owner-installed tool): pending.
