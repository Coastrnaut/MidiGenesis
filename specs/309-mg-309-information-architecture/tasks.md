# Tasks: MG-309 Information architecture

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/capability-map-format.md, quickstart.md
**Tests**: required (constitution V: test-first; checker plus negative self-test).

## Phase 1: Setup

- [X] T001 Allow Round 3 feature IDs (MG-302..MG-581) and categories hci/accessibility/design-system in scripts/research_check.py and update tests/scripts/test_research_check.py (out-of-range test uses MG-582)
- [X] T002 [P] Register verified sources S380..S383 (and S384..S398 used by MG-310..MG-313) in docs/research/sources.json and docs/research/source-register.md; run `python -I scripts/research_check.py`
- [X] T003 [P] Create tests/round3_ux.cmake and include it from tests/CMakeLists.txt inside the Python3_FOUND guard

## Phase 2: Foundational

- [X] T004 Implement the named-object extractor scripts/ux_gui_inventory.py (literal setObjectName, known helpers, family `generatorParam_*`, failure on unknown non-literal naming sites)

## Phase 3: User Story 1 - Every existing capability has a home (P1)

**Independent test**: `python -I scripts/ux_capability_check.py` reports 0 orphans/0 stale/0 defects; self-test detects each defect class.

- [X] T005 [US1] Write negative self-test tests/scripts/test_ux_capability_check.py (orphan, stale, duplicate, bad workspace, bad level, steps outside 0..3, empty path, Professional row without AI-first route, unknown naming site, unreadable inventory JSON, inventory name unmapped, missing header)
- [X] T006 [US1] Implement scripts/ux_capability_check.py per contracts/capability-map-format.md
- [X] T007 [US1] Record red-phase log in .autonomy/evidence/MG-309/red-phase.log (checker and self-test fail before the map exists)
- [X] T008 [US1] Write docs/round3/ux/capability-map.md: one row per extracted object (workspace ∈ Compose, Edit, Arrange, Analyze, History, Global; level ∈ AI-first, Professional, Both; steps integer 0..3), dialogs and menus, alias rows for duplicates
- [X] T009 [US1] Register CTest `ux.capability_map` and `ux.capability_map_negative` in tests/round3_ux.cmake with PASS_REGULAR_EXPRESSION

## Phase 4: User Story 2 - Five workspaces sharing one song (P1)

- [X] T010 [US2] Write docs/round3/ux/information-architecture.md: five workspaces (purpose, tasks, regions, panels, Ctrl+1..5), Global surface, shared-state rule and invariants (FR-004, FR-013)
- [X] T011 [US2] Extend the checker to require each workspace section and both level sections in information-architecture.md

## Phase 5: User Story 3 - AI-first and professional levels (P2)

- [X] T012 [US3] Document levels, level switch shortcut and command search in docs/round3/ux/information-architecture.md; ensure every Professional row in the map names an AI-first route (FR-011, FR-012)

## Phase 6: User Story 4 - Global header and common transport (P2)

- [X] T013 [US4] Document header elements with source of truth and states (song/version, durable revision, save state, draft/accepted, provider/task status with real counts, transport, tempo/key/meter); checker requires all header element names

## Phase 7: Polish

- [X] T014 [P] Write research notes docs/round3/research/information-architecture.md (S380..S383, decisions, limits, alternatives, tests)
- [X] T015 (Release ctest only; native build skipped per lead speed rule 2026-11-30 for design/doc features) Native verification: configure, Debug and Release build, `ctest -R "^ux\.capability|governance\.research_register"` Release and core-only; save logs to .autonomy/evidence/MG-309/
- [X] T016 Scoped commit for MG-309

## Dependencies

T001 → T002; T004 → T005 → T006 → T007 → T008 → T009; T010..T013 after T008; T015 after all; T016 last.
Parallel: T002, T003, T014.

## Strategy

MVP = Phase 3 (orphan-free map with checker). Phases 4-6 complete the IA document.

## Phase 8: Convergence

- [X] T017 Enforce in scripts/ux_capability_check.py that provider, credential and budget controls (Models dock, Provider studio, key/account controls) have steps >= 1 so they are not shown in the default AI-first view, with a negative case in tests/scripts/test_ux_capability_check.py per FR-012 (partial)
