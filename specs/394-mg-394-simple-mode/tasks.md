# Tasks: MG-394 Simple mode

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/simple-mode-contract.md](contracts/simple-mode-contract.md)
**Tests**: required (constitution V, test-first). Red phase recorded before implementation.

## Phase 1: Setup

- [X] T001 Register `core.shell_simple` (tests/shell.cmake), `test_simple_mode` RUN_SERIAL, and `ux.studio2_first_song` (tests/CMakeLists.txt, RUN_SERIAL, offscreen)

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/shell_simple_check.cpp: refusal table ("prompt <= 4000 chars", "tempo 40..200", "length 60..1200 s", tonic 0..11/known scale, unknown style, empty brief), overrides, offline compose of the request, exhaustive flow table, journey count, no percentage/estimate texts
- [X] T003 Write tests/gui/test_simple_mode.cpp: page controls and spoken names; empty state; refusal shown and no job; create -> Created -> Listen plays -> Open in Edit; cancel and failure leave the song unchanged; attached and legacy save texts
- [X] T004 Declare include/midigenesis/shell/simple.h with a stub src/shell/simple.cpp; record the failing core run in .autonomy/evidence/MG-394/red-phase.log

## Phase 3: User Story 1 - first song in <= 3 primary actions (P1)

- [X] T005 [US1] Implement simpleRequest and FirstSongFlow in src/shell/simple.cpp
- [X] T006 [US1] Implement src/gui/simple_compose_page.{h,cpp} (Create -> MainWindow::composeAsync; job state; Listen -> actionPlay; Open in Edit -> StudioShell::switchTo)
- [X] T007 [US1] Host the page as the Compose page in src/gui/studio_shell.{h,cpp} (composePage())
- [X] T008 [US1] Add `--shell studio2` journey S1/simple to tests/tools/ux_baseline.cpp (fresh song workspace setup outside the count; type, Create song, Listen; oracle playing + committed `w1-` revision + read-only reopen sees the same notes; summary line; exit 1 when primary > 3)

## Phase 4: User Story 2 - musical settings (P1)

- [X] T009 [US2] Style/tempo/length/key controls with "From the description" defaults and explicit override in src/gui/simple_compose_page.cpp

## Phase 5: User Story 3 - honest progress and failure (P2)

- [X] T010 [US3] Job state from JobManager::state, Cancel, Try again with a new seed in src/gui/simple_compose_page.cpp

## Phase 6: User Story 4 - empty state (P2)

- [X] T011 [US4] Empty-state text and disabled Create song in src/gui/simple_compose_page.cpp

## Phase 7: Polish

- [X] T012 [P] Capability map rows for the page controls (docs/round3/ux/capability-map.md)
- [X] T013 [P] Research note docs/round3/research/simple-mode.md; sources S674, S675; research checks
- [X] T014 Release build, targeted ctest (incl. ux.usability_baseline unchanged), Qt-free core build + core ctest; logs in .autonomy/evidence/MG-394/

## Dependencies

T001 -> T002-T004 (red) -> US1 (T005-T008) -> US2 (T009) -> US3 (T010) -> US4 (T011) -> Polish.

## Implementation strategy

MVP = US1 measured by the harness; US2-US4 complete the page.
