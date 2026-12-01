# Tasks: MG-397 Global project header

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/header-contract.md, quickstart.md
**Tests**: required (constitution V, test-first). Red phase recorded in `.autonomy/evidence/MG-397/`.

## Phase 1: Setup

- [X] T001 Merge main with the Studio 2.0 shell (MG-392..MG-396) into the worktree so `include/midigenesis/shell/` and `src/gui/studio_shell.*` exist
- [X] T002 Register `shell_header_check` (core.shell_header) and mark `test_project_header` RUN_SERIAL in tests/shell.cmake

## Phase 2: Foundational (tests first)

- [X] T003 [P] Write the Qt-free check tests/core_standalone/shell_header_check.cpp: contract table (>= 12 rows from contracts/header-contract.md), 200 random SaveTracker sequences ("Saved" iff the last event was a commit, always numbered), legacy and read-only rows, checkpoint texts, provider grouping incl. unknown profile, Models panel merge and running provider jobs, elision at 40 characters with complete tooltip
- [X] T004 [P] Write tests/gui/test_project_header.cpp: studio2 window on a temporary workspace; header present above the tabs; 5 committed edits -> revision equals head sequence; pending edit -> Not saved with safe revision; read-only second window -> Read-only; classic window has no `projectHeader` and its save badge text is unchanged; no QNetworkAccessManager child after refreshes
- [X] T005 Build and record the red phase (compile failure: project_header.h missing) in .autonomy/evidence/MG-397/red-phase-build.log

## Phase 3: User Story 1 - Know exactly what is saved (P1)

- [X] T006 [US1] Declare HeaderSave, StorageMode, HeaderInput, HeaderElement, HeaderView, headerSaveLabel, buildProjectHeader in include/midigenesis/shell/project_header.h
- [X] T007 [US1] Implement the save derivation exactly per contracts/header-contract.md ("Saved" only from tracker Saved with a revision; safe revision otherwise; retry only when failed) in src/shell/project_header.cpp

## Phase 4: User Story 2 - Song, branch and revision (P1)

- [X] T008 [US2] Song, branch ("<branch> (accepted)" / "(draft)") and revision elements with 40-character elision and complete tooltips/spoken names in src/shell/project_header.cpp
- [X] T009 [US2] ProjectHeaderBar widget (labels headerSong, headerBranch, headerRevision, headerSaveState, headerDrafts, headerProviders; button headerRetrySave -> actionRetrySave) in src/gui/project_header_bar.{h,cpp}
- [X] T010 [US2] Host the bar as a header row in StudioShell (studio2 only) and refresh on document changed / saveStateChanged in src/gui/studio_shell.{h,cpp}

## Phase 5: User Story 3 - Active providers (P2)

- [X] T011 [US3] providerBadges(RoutingTable, ProviderProfileRegistry) and the provider element ("Offline" or kinds plus running provider jobs), mergeProvider, isLoopbackEndpoint in src/shell/project_header.cpp
- [X] T012 [US3] Feed routing, profiles, the Models panel provider and the queued/running provider job count from MainWindow (read-only accessors; provider job ids tracked) in src/gui/mainwindow.{h,cpp} and src/gui/project_header_bar.cpp

## Phase 6: User Story 4 - Draft checkpoint status (P3)

- [X] T013 [US4] Drafts element from the MG-343 checkpoint view (failure / not kept yet / kept hh:mm:ss UTC / no drafts) in src/shell/project_header.cpp and the bar

## Phase 7: Polish

- [X] T014 [P] Research note docs/round3/research/project-header.md; sources S720, S721 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md
- [X] T015 [P] Capability map row and UX inventory regeneration (docs/round3/ux/capability-map.md, scripts/ux_gui_inventory.py outputs)
- [X] T016 Release build, targeted ctest (core.shell_header, test_project_header, regression suites from plan.md), Qt-free core build and core.shell_header; logs in .autonomy/evidence/MG-397/
- [X] T017 Evidence README .autonomy/evidence/MG-397/README.md and scoped commit

## Dependencies

T001 -> T002 -> (T003, T004) -> T005 -> US1 -> US2 -> US3 -> US4 -> Polish. US3/US4 core parts only touch
project_header.cpp and may be done with US1 in one pass.

## Parallel examples

T003 and T004 (different files); T014 and T015.

## Implementation strategy

MVP = US1 + US2 (the acceptance: committed state, no ambiguous Saved). US3 and US4 complete the header.

## Phase 8: Convergence

- [X] T018 Refresh the provider badge when the Models panel provider changes (ModelManager::providerChanged) and cover it in tests/gui/test_project_header.cpp per FR-005 (partial)
