# Tasks: MG-336 Architecture integration

**Input**: specs/336-mg-336-architecture-integration/ (plan.md, spec.md, contracts/checks.md, data-model.md)
**Tests**: required (negative tests first; red log before rules and inventory exist).

## Phase 1: Setup

- [X] T001 Register `governance.edit_paths` and `governance.edit_paths_negative` next to governance.architecture in tests/CMakeLists.txt

## Phase 2: User Story 1 - One door for every edit (P1)

- [X] T002 [US1] Write negative tests (missing file, missing symbol, unknown service operation, uncovered change kind, clean pass) in tests/scripts/test_edit_paths_check.py
- [X] T003 [US2] Add negative cases for the new rules (QWidget include in src/workspace_qt, Qt6::Network linked into midigenesis_ws, QString include in src/workspace, insertRevision call in src/gui, SqliteWorkspaceStore::open in src/gui/mainwindow.cpp) to tests/scripts/test_arch_check.py
- [X] T004 Record the red-phase log (checker and inventory absent, new arch rules absent) in .autonomy/evidence/MG-336/red.log
- [X] T005 [US1] Write the inventory table (columns "Kind | Edit path | Entry file | Entry symbol | Service operation | Actor") covering every change kind and host in docs/round3/architecture/edit-paths.md
- [X] T006 [US1] Implement scripts/edit_paths_check.py per contracts/checks.md

## Phase 3: User Story 2 - Boundaries cover the workspace modules (P1)

- [X] T007 [US2] Extend docs/architecture/dependency-rules.json (core paths; storage and wscli layers; include, link and construct rules)
- [X] T008 [US2] Write ADR docs/architecture/adr/0008-workspace-single-authority.md (Status Accepted, Context, Decision, Consequences, Rules listing every new rule id)

## Phase 4: User Story 3 - Historical gates and regression (P1)

- [X] T009 [US3] Run governance.round3_migration and governance.baseline_integrity; log in .autonomy/evidence/MG-336/
- [X] T010 [US3] Configure and build Release; run the full Release CTest (-j 16) and the full core-only CTest; record counts and investigate any failure in .autonomy/evidence/MG-336/

## Phase 5: Polish

- [X] T011 [P] Research note docs/round3/research/mg-336-architecture-integration.md; source S596; research checks

## Dependencies

T001 -> T002/T003 -> T004 -> T005-T008 -> T009-T010 -> T011.

## Implementation strategy

MVP = edit-path check; then rules; then the regression evidence.

## Phase 6: Convergence

- [ ] T012 Merge main (which fixes the keyboard reference row, 3b3c1c4), resolve register and test-registration conflicts, rebuild Release and rerun test_keyboard_action_map, governance.* and research.* with logs in .autonomy/evidence/MG-336/ per US3/AC2 (partial)
