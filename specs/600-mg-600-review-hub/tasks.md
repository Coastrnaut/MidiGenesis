# Tasks: MG-600 Review hub

**Input**: plan.md, spec.md, data-model.md, contracts/review-hub.md, research.md
**Tests**: required (test-first, constitution V).

## Phase 1: Setup

- [X] T001 Create tests/round4_workspace.cmake and include it once from tests/CMakeLists.txt (Round 4 workspace reorganization tests)
- [X] T002 Add src/gui/review_hub.cpp and src/gui/review_hub_wiring.cpp to src/gui/CMakeLists.txt; add src/shell/review_hub.cpp to the mg_core sources if they are not globbed

## Phase 2: Foundational (Qt-free table)

- [X] T003 Write the failing core check tests/core_standalone/shell_review_hub_check.cpp: 7 sections in order approvals, proposals, compare, alternatives, analysis, findings, history with keys 1..7; ids unique across views and actions; letters "unique within the section" and A..Z; every view/action names an existing section; validate() empty; routeFor covers the 46 Review catalogue ids read from docs/round4/ux/ia-catalogue.json (path as argument) with steps <= 2 and no extra routed id; historySection() == "history"; defaultSection() == "approvals"; purposes at most 200 characters
- [X] T004 Register core.shell_review_hub in tests/round4_workspace.cmake; record the red log in .autonomy/evidence/MG-600/red-core-review-hub.log
- [X] T005 Implement include/midigenesis/shell/review_hub.h and src/shell/review_hub.cpp per contracts/review-hub.md (sections, views, actions, dialog routes, routeFor, validate)

## Phase 3: User Story 1 - decide from the inbox (P1)

- [X] T006 [US1] Write the failing tests/gui/test_review_hub.cpp: studio2 window offscreen (temporary settings), buildReviewHub; Approvals is the first-time section; Approve/Reject/Compare/Refresh buttons exist, disabled with a reason in words without a song workspace; the chosen section is stored in ui/review/section and restored by a new hub (unknown value -> approvals); record red log .autonomy/evidence/MG-600/red-test-review-hub.log
- [X] T007 [US1] Implement ReviewHub widget in src/gui/review_hub.h/.cpp (section list, action bars, view tabs, placeholders, preference ui/review/section)
- [X] T008 [US1] Implement inbox actions bound to ApprovalInboxPanel (approveSelected, rejectSelected, compareSelected, refresh) in src/gui/review_hub.cpp

## Phase 4: User Story 2 - compare, alternatives, analysis (P1)

- [X] T009 [US2] Test: for each of the 46 catalogue items, perform routeFor's steps by keyboard from a fresh hub and assert the target view or control is visible after <= 2 steps (tests/gui/test_review_hub.cpp)
- [X] T010 [US2] Implement src/gui/review_hub_wiring.h/.cpp: adopt composer tabs approvals/workbench/proposal/variants, Compare dock, Variations/Quality/Evaluation dock contents, analyze page, history page, a TimelineComparisonPanel; bind commands by object name; inner tab selectors for CompareDock tabs and RoleViewsHost::showView

## Phase 5: User Story 3 - History and Ctrl+5 (P2)

- [X] T011 [US3] Test: showHistory() shows History with its commands; Restore version button mirrors the window action's enabled state and triggers the same action (tests/gui/test_review_hub.cpp)
- [X] T012 [US3] Implement showHistory and command mirroring in src/gui/review_hub.cpp

## Phase 6: User Story 4 - role findings (P2)

- [X] T013 [US4] Test: AI findings > Conflicts brings the role views host's conflicts view to front (tests/gui/test_review_hub.cpp)

## Phase 7: User Story 5 - keyboard and accessibility (P1)

- [X] T014 [US5] Test: zero pointer events across the walk; Alt+1..7 move focus into the action bar; letter keys trigger; every section item, view tab and action button has accessible name and description (tests/gui/test_review_hub.cpp)
- [X] T015 [US5] Implement shortcuts and accessible texts in src/gui/review_hub.cpp

## Phase 8: Edge cases and invariants

- [X] T016 Test: a view taken by another parent shows the placeholder; showView brings it back with its state (same object); revision and selection unchanged across all section switches; no QNetworkAccessManager child; the role views host stays hosted after RoleViewsHost::rebuild (another song) (tests/gui/test_review_hub.cpp)
- [X] T017 Test: setLevel(Simple) hides only non-Simple sections/actions and an explicit showSection reveals one (seam for MG-602)

## Phase 9: Polish

- [X] T018 Run Release build, core Release build, targeted ctest; save logs in .autonomy/evidence/MG-600/
- [X] T019 Run existing regression tests touching composer tabs, compare dock and roles (ctest -R "test_studio_shell|test_compare|test_role|test_composer") and save the log
- [X] T020 Document the MG-596 join seam in specs/600-mg-600-review-hub/quickstart.md

## Dependencies

T001-T002 → T003-T005 → US1 → US2 → US3/US4 → US5 → edge → polish. Tests precede their implementation tasks.

## Parallel opportunities

T003 and T006 test files are independent [P] once Setup exists.

## MVP

US1 + US2 (inbox and the 46-item reachability walk).

## Phase 10: Convergence

- [x] T021 Add the hub to the MG-596 Review page container and route Ctrl+5 to ReviewHub::showHistory() (buildReviewHub with adoptPages) per FR-008 (partial; blocked: MG-596 is not in main at the end of this branch; the seam is documented in quickstart.md)

## Follow-up 2026-12-02 (convergence, append-only)

Divergence recorded at the MG-600 pass: the Review hub's last-section preference (ui/review/section) was not stored
when the Studio shell built the hub, because `buildReviewHub` read the settings from `window->studioShell()`, which is
still null while the shell's constructor runs. Fix: `ReviewHubWiringOptions::prefs` lets the caller hand the hub its
settings; `StudioShell::buildReviewHub` passes its own `settings()` (the window's settings file). The level rule is
unchanged: a section shown on explicit request (Ctrl+5 at Simple) stays revealed until the level changes; a stored
section the level hides is not shown at start, but the stored choice is kept.

- [x] T022 Test: the section chosen in the shell's hub list is written to the window's settings file and a new window over the same settings opens Review on it; Ctrl+5 stores History and a restart reopens Review > History; Ctrl+4 from History stores and restores the default section (tests/gui/test_review_hub.cpp shellSectionSurvivesRestart)
- [x] T023 Test: at the Simple level Ctrl+5 reveals History, a later view-state change keeps it shown and in front, and a restart at Simple reopens Review > History shown (tests/gui/test_review_hub.cpp simpleLevelHistoryByCtrl5)
- [x] T024 Implement `ReviewHubWiringOptions::prefs` (src/gui/review_hub_wiring.{h,cpp}) and pass the shell's settings from `StudioShell::buildReviewHub` (src/gui/studio_shell.cpp)
- [x] T025 Run the Release build and `ctest --preset windows-msvc-release -R "review|level|studio_pages|panels_tab|palette|journey"` plus `-R "^(governance|docs)\."`; logs in .autonomy/evidence/MG-600/followup-20261202/
