# Tasks: MG-293 Composer workbench

**Input**: Design documents from `specs/293-mg-293-composer-workbench/` (spec, plan, research, data-model, contracts/workbench.md, quickstart)

**Tests**: Required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create the original fixture plan with a locked chord bar, two engine tracks and a theme track in tests/fixtures/mgl/workbench/plan.mgl
- [X] T002 Create the evidence directory .autonomy/evidence/MG-293/

## Phase 2: Foundational (tests first, then core)

- [X] T003 Write the core header stub (declarations only per contracts/workbench.md) in include/midigenesis/orchestration/workbench.h
- [X] T004 [P] Write core QtTest tests (plan storage round trip, fingerprint, lock digest, offline proposals deterministic and lock-free, preview no-mutation and diff vs independent applyTransaction, revise refusals `workbench.revise.not_applicable`/`workbench.revise.range`/locked chord at preview, approval gate `workbench.no_preview`/`workbench.stale_preview`/`workbench.refused_preview`) in tests/unit/test_composer_workbench_core.cpp
- [X] T005 [P] Write the Qt-free check (load, propose, preview, approve, lock digest) in tests/core_standalone/composer_workbench_check.cpp and register `core.composer_workbench_standalone` in tests/CMakeLists.txt
- [X] T006 [P] Write the offscreen GUI journey test in tests/gui/test_composer_workbench.cpp (see US1..US5 tasks)
- [X] T007 Build to capture the red phase (missing definitions/panel) into .autonomy/evidence/MG-293/red-phase-build.log
- [X] T008 Implement plan storage (`planState`, `withPlan`, `kPlanMetadataKey` "mgl.plan"), `fingerprint`, `lockDigest`, `loadPlan` (compile over current when it holds locks) in src/orchestration/workbench.cpp

## Phase 3: User Story 1 - Review a proposal and approve it (P1) MVP

**Goal**: proposals, approval as one undo step, exact undo/redo, locks preserved.
**Independent Test**: GUI journey fingerprints before/after approve, undo, redo; lock digest constant.

- [X] T009 [US1] Implement `offlineProposals` (harmony_specialist, expression_specialist, rhythm_specialist, revision_specialist; trial-applied; <= 8; provenance Offline) in src/orchestration/workbench.cpp
- [X] T010 [US1] Implement `transactionDigest`, `preview` (copy, applyTransaction, plan stored in candidate, diff, empty proposal refused `workbench.empty_proposal`) and `approvedComposition` (gate + lock digest equality `workbench.lock_changed`) in src/orchestration/workbench.cpp
- [X] T011 [US1] Implement the panel (Plan/Proposals/Tools/Roles tabs; generate, select, compare, approve via one StudioDocument::apply; stale on document change) in src/gui/composer_workbench.h and src/gui/composer_workbench.cpp
- [X] T012 [US1] Add the dock and a View-menu toggle (minimal edit) in src/gui/mainwindow.h and src/gui/mainwindow.cpp

## Phase 4: User Story 2 - Compare and audition (P1)

- [X] T013 [US2] Implement `criticSummary` (count + first three findings, error text) in src/orchestration/workbench.cpp
- [X] T014 [US2] Show diff and critic summaries in the compare view; audition current/candidate via mg::qt::PreviewPlayer without changing the document in src/gui/composer_workbench.cpp

## Phase 5: User Story 3 - Revise a proposal (P2)

- [X] T015 [US3] Implement `revise` (fields per op kind: revise_chord bar/chords; adjust_track velocityOffset -126..126, transpose -127..127, program 0..127, mute; regenerate_phrase seed; remove) in src/orchestration/workbench.cpp
- [X] T016 [US3] Add the revise form (op selector, fields, Apply revision, Remove op) that discards the preview in src/gui/composer_workbench.cpp

## Phase 6: User Story 4 - Tool browser (P3)

- [X] T017 [US4] Read-only tool list from mcp::builtinRegistry() with text filter in src/gui/composer_workbench.cpp; link mg_mcp in src/gui/CMakeLists.txt

## Phase 7: User Story 5 - Plan view and roles (P3)

- [X] T018 [US5] Plan text view, outline with lock marks, load-plan action with diagnostics, role profile list in src/gui/composer_workbench.cpp

## Phase 8: Polish

- [X] T019 Accessible names on every control in src/gui/composer_workbench.cpp
- [X] T020 Add the MG-293 entry to docs/research/round2-musical-intelligence.md
- [X] T021 Build Debug+Release, run targeted Release tests, core-only configure/build/tests; save logs in .autonomy/evidence/MG-293/
- [X] T022 Regression: run existing studio GUI tests (test_studio, test_mgl_editor) in Release; save log

## Dependencies

T001-T003 → T004-T006 → T007 → T008 → US1 (T009-T012) → US2, US3, US4, US5 (panel file shared, sequential) → Polish.
Parallel: T004, T005, T006 (different files).

## Implementation Strategy

MVP = US1 (core + panel approve/undo). Then compare/audition, revise, tools, plan view; final logs.

## Phase 9: Convergence

- [X] T023 Add a mute selector (unchanged/on/off) to the revise form in src/gui/composer_workbench.cpp per FR-011 (partial)
