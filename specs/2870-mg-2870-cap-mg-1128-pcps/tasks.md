# Tasks: song flow dry-run prerequisites and a refused plan re-opened at its error (MG-2870)

## Phase 1: Setup

- [X] T001 Declare `launchPrerequisites`, `refusedPlanJson`, `retainedJson` in src/cli/studio/studio_song_launch.h

## Phase 2: User Story 1 - dry-run prerequisites (P1)

- [X] T002 [US1] Implement `launchPrerequisites` in src/cli/studio/studio_song_launch.cpp; add it to the would_send result and to the consent/budget error result in src/cli/studio/studio_song.cpp

## Phase 3: User Story 2 - refused plan re-opened (P1)

- [X] T003 [US2] Implement `refusedPlanJson`; on a refused plan put it in the error result and the flow record (also with `--fallback offline`); show it in `studio song status` (src/cli/studio/studio_song.cpp)

## Phase 4: User Story 3 - retained work (P2)

- [X] T004 [US3] Implement `retainedJson`; add it to the refused-plan error result

## Phase 5: Tests and polish

- [X] T005 Name the new fields in the create and status output schemas in src/cli/studio/studio_song.cpp; regenerate the generated references
- [X] T006 Test program tests/cli/studio/song/song_launch_check.cpp and `cli.studio_song_launch` in tests/cli/CMakeLists.txt: three dry runs, the refused plan in create and status, retained work, planted copies rejected
- [X] T007 Targeted tests (cli.studio_song_launch, cli.r6_studio_song, cli.studio_song.*, governance interface index and honesty) and results recorded

## Phase 6: Convergence

- [X] T008 Add a `--fallback offline` case to tests/cli/studio/song/song_launch_check.cpp: the plan is refused, the flow continues offline with the fallback announced, and `studio song status` still shows the refused plan per Clarifications Q3 (partial)
