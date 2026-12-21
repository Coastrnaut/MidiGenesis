# Tasks: The wizard's sliders change the song

**Input**: Design documents from `specs/2791-mg-2791-extends-mg-108-composition-wizard/`

**Tests**: requested by the ledger. A task is ticked only after it was built and run.

## Phase 1: Setup

- [ ] T001 Register `backlog.r8_518.ac01` in tests/qt/CMakeLists.txt for tests/gui/test_wizard_dials.cpp

## Phase 2: Foundational

- [ ] T002 Write `applyWizardDials` in include/midigenesis/ai/ai.h and src/ai/ai.cpp: energy "+ (complexity - 0.5) x 0.6, clamped to 0..1"; creativity "<= 0.3" restating, ">= 0.7" lead chord_snap 0; nothing at 0.5 (FR-002, FR-003, FR-004)

## Phase 3: User Story 1 - A busier or sparser song (P1)

- [ ] T003 [US1] Call it from `CompositionWizard::request()` in src/gui/panels.cpp and give both sliders a tool tip and accessible description (FR-001, FR-006)
- [ ] T004 [US1] Write tests/gui/test_wizard_dials.cpp: default song equal to the request built without the dials; note counts at 10, 50 and 90 (SC-001, SC-002)

## Phase 4: User Story 2 - Repetition and freedom (P1)

- [ ] T005 [US2] Extend tests/gui/test_wizard_dials.cpp: Creativity 10 and 90 differ from 50, 40 and 60 equal it; the model path is not touched (SC-003, FR-005)

## Phase 5: Polish and proof

- [ ] T006 Build; run backlog.r8_518.ac01 and the wizard and AI suites (test_ai, test_accessible_naming, test_focus_traversal, test_keyboard_journey, test_provider_entrypoints)
- [ ] T007 Planted fault: request() without the dials (MG-108 reverted); record the failing line in evidence/results.md (SC-004)

## Dependencies

T002 before T003; T003 before T004 and T005; T006 and T007 last.
