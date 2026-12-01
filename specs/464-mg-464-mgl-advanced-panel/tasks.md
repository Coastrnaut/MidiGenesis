# Tasks: MG-464 MGL advanced panel

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/mgl-compile-guard.md, quickstart.md
**Tests**: required (constitution V; red log before implementation).

## Phase 1: Setup

- [X] T001 Register `core.mgl_compile_guard` (mgl_compile_guard_check, mg_core, PASS_REGULAR_EXPRESSION "mgl_compile_guard_check: OK") in tests/composer_controls.cmake
- [X] T002 Add include/midigenesis/workspace/mgl_compile_guard.h per contracts/mgl-compile-guard.md with a stub src/workspace/mgl_compile_guard.cpp (always Allowed)

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/mgl_compile_guard_check.cpp: full decision table over planState {none, attached, detached} x songHasNotes x planValid x dryRunCurrent x confirmed with the expected outcome and code per data-model.md; confirmationKey differs when any of revision, token or seed differs
- [X] T004 Write tests/gui/test_mgl_advanced_panel.cpp (offscreen, real workspace): compile, hand edit (detached), dry run, Apply refused with mgl.panel.confirm_replace and score unchanged; text edit clears the pending confirmation; second Apply compiles; undo restores the hand-edited score exactly; attached compile without confirmation; existing music without plan needs confirmation
- [X] T005 Record the failing runs in .autonomy/evidence/MG-464/red-phase.log

## Phase 3: User Story 1 - no silent overwrite (P1)

- [X] T006 [US1] Implement compileGuard and confirmationKey in src/workspace/mgl_compile_guard.cpp (FR-001, FR-005, FR-008)
- [X] T007 [US1] Wire the guard into MglEditorPanel::applyPlan (workspace mode): arm and refuse with the dry-run change count, compile on a matching second Apply, disarm on text change; add confirmationPending() in src/gui/mgl_editor.{h,cpp} (FR-001..FR-004)

## Phase 4: User Story 2 - draft saved (P1)

- [X] T008 [US2] In tests/gui/test_mgl_advanced_panel.cpp: type source, force the periodic checkpoint, close and reopen the workspace, the restored draft equals the text byte for byte and the plan state is unchanged (FR-006, FR-007, SC-003)

## Phase 5: User Story 3 - advanced workspace (P2)

- [X] T009 [US3] In tests/gui/test_mgl_advanced_panel.cpp: the studio window in the professional Compose workspace shows dockMgl; source, diagnostics, Format, Dry run, Apply, seed and Save draft have accessible names and Tab focus (FR-009, SC-004)
- [X] T010 [US3] Label the preview button "Dry run" (object name unchanged) with accessible descriptions for Dry run and Apply in src/gui/mgl_editor.cpp; update docs/round3/ux/capability-map.md and regenerate docs/round3/ux/inventory.* if their checks require it

## Phase 6: Polish

- [X] T011 [P] docs/round3/research/mgl-advanced-panel.md; S832 in docs/research/sources.json and source-register.md; python -I scripts/research_check.py
- [X] T012 Release build, targeted ctest (feature tests, test_mgl_editor, test_mgl_workspace, ux.*), core Release build and core ctest; logs in .autonomy/evidence/MG-464/
- [X] T013 Commit (scoped, no attribution)

## Dependencies

Setup -> red -> US1 -> US2 -> US3 -> Polish.

## Real validation (optional, separate)

None (offline compiler; no provider).
