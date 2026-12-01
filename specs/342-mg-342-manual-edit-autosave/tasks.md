# Tasks: MG-342 Manual edit autosave

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/autosave.md, quickstart.md
**Tests**: required (constitution V, test-first). Real validation (a person editing in the studio) is optional and not
claimed; all evidence is automated.

## Phase 1: Setup

- [X] T001 Create tests/workspace_saving.cmake (included from tests/CMakeLists.txt) registering `core.workspace_autosave_standalone` from tests/core_standalone/workspace_autosave_check.cpp (links mg_core only; PASS regex "workspace_autosave_check: OK")
- [X] T002 Add header skeleton include/midigenesis/workspace/autosave.h with the contract declarations (constants 500/2000/2000/10000) so the red-phase test compiles against stubs in src/workspace/autosave.cpp

## Phase 2: Foundational

- [X] T003 Add `SaveTracker::discardPending()` to include/midigenesis/workspace/durability.h and src/workspace/durability.cpp (pending/saving -> saved when commits > 0, else clean; failure stays sticky; no commit counted)
- [X] T004 Write the red-phase core check tests/core_standalone/workspace_autosave_check.cpp (all scenarios below) and record the failing run in .autonomy/evidence/MG-342/red-phase.log

## Phase 3: User Story 1 - finished edits stored without Save (P1)

- [X] T005 [US1] Test: one edit -> no write before 500 ms, one version at 500 ms with the edited score (FR-001, SC-001) in tests/core_standalone/workspace_autosave_check.cpp
- [X] T006 [US1] Test: burst of 10 edits 100 ms apart -> exactly one version, label lists edits bounded to 2000 bytes (FR-002, SC-002)
- [X] T007 [US1] Test: continuous edits every 300 ms -> commit at first+2000 ms (FR-001 maximum delay); options outside 0..2000 / debounce..10000 refused with ws.autosave.options; debounce 0 commits at once (FR-010)
- [X] T008 [US1] Implement EditAutosave scheduling (completed, deadline, tick, flush) in src/workspace/autosave.cpp committing through DocumentBridge::edit

## Phase 4: User Story 2 - previews transient (P1)

- [X] T009 [US2] Test: 500 preview updates over 10 simulated minutes -> writesAttempted 0, tracker state unchanged, stored sequence unchanged; cancel -> shown() equals working(); completed after preview stores once (FR-003, NFR-001, SC-002)
- [X] T010 [US2] Implement preview slot (beginPreview replaces, updatePreview, cancelPreview, shown) in src/workspace/autosave.cpp

## Phase 5: User Story 3 - truthful badge (P1)

- [X] T011 [US3] Test: badge oracle at every step: pending/saving/saved; when saved, badge.version == stored head sequence read back from the store (FR-004, SC-003)
- [X] T012 [US3] Test: failNextCommitForTest -> Failed, pending kept, shown unchanged, criticalPersistenceAvailable false, tick does not retry, retry() commits one version and clears failure (FR-005, SC-004)
- [X] T013 [US3] Test: locked-track edit refused -> Refused, pending discarded, shown == head, tracker not failed; noop edit -> NoChange, no version; read-only store -> Refused (ws.service.read_only), nothing written (FR-006, Edge Cases)
- [X] T014 [US3] Implement saveBadge/badgeStateName and outcome classification (research R4) in src/workspace/autosave.cpp

## Phase 6: User Story 4 - flush before other actions (P2)

- [X] T015 [US4] Test (core): pending edit then flush() then bridge undo -> two versions (edit, undo) and head content equals the original (FR-007)
- [X] T016 [US4] Integrate into src/gui/document.{h,cpp}: attached-mode EditAutosave + SaveTracker + single-shot QTimer re-armed at deadline(); comp() = shown(); flush before undo, redo, approve, acceptWorkbenchPreview, acceptStoredCandidate, commitPlan, save (export); setAutosaveOptions, flushAutosave, retrySave, saveBadge, preview methods, saveStateChanged signal; debounce 0 default keeps MG-327 behaviour
- [X] T017 [US4] MainWindow badge in src/gui/mainwindow.{h,cpp}: status-bar QLabel objectName saveBadge, accessible name "Save status: <text>", Retry save action (enabled only when failed), Options::autosaveDebounceMs = 500 applied after attach; flush on close
- [X] T018 [US4] GUI test tests/gui/test_studio_autosave.cpp on a real temporary workspace: QTimer commit after debounce, badge text and accessible name, preview transient, undo flushes first, legacy badge never names a version

## Phase 7: Polish

- [X] T019 [P] Research note docs/round3/research/mg-342-manual-edit-autosave.md; sources S640 (QTimer), S641 (Office AutoSave) in docs/research/sources.json and docs/research/source-register.md; research-review inventory rows; run scripts/research_check.py and research_review_check.py
- [X] T020 Release build, targeted ctest (autosave, studio_autosave, document bridge, document workspace, durability), Qt-free core build + ctest; logs to .autonomy/evidence/MG-342/ with README and source revision
- [X] T021 Commit MG-342 scoped (spec, code, tests, docs, evidence)

## Dependencies

T001-T004 before stories; US1 -> US2 -> US3 share autosave.cpp (sequential); US4 after US1-US3; Polish last.

## Parallel opportunities

T019 (docs/research) parallel with T016-T018.

## Implementation strategy

MVP = US1 + US2 + US3 in core (all P1), then studio integration (US4).

## Phase 8: Convergence

- [X] T022 Add a studio test that closes the attached window with a pending edit (stored before close) and with a failing store (close refused by the decider, nothing claimed saved) per US4/AC2 (partial)
