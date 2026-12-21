# Tasks: song flow dry-run prerequisites and a refused plan re-opened at its error (MG-2870)

## Phase 1: Setup

- [ ] T001 Declare `launchPrerequisites`, `refusedPlanJson`, `retainedJson` in src/cli/studio/studio_song_launch.h

## Phase 2: User Story 1 - dry-run prerequisites (P1)

- [ ] T002 [US1] Implement `launchPrerequisites` in src/cli/studio/studio_song_launch.cpp; add it to the would_send result and to the consent/budget error result in src/cli/studio/studio_song.cpp

## Phase 3: User Story 2 - refused plan re-opened (P1)

- [ ] T003 [US2] Implement `refusedPlanJson`; on a refused plan put it in the error result and the flow record (also with `--fallback offline`); show it in `studio song status` (src/cli/studio/studio_song.cpp)

## Phase 4: User Story 3 - retained work (P2)

- [ ] T004 [US3] Implement `retainedJson`; add it to the refused-plan error result

## Phase 5: Tests and polish

- [ ] T005 Name the new fields in the create and status output schemas in src/cli/studio/studio_song.cpp; regenerate the generated references
- [ ] T006 Test program tests/cli/studio/song/song_launch_check.cpp and `cli.studio_song_launch` in tests/cli/CMakeLists.txt: three dry runs, the refused plan in create and status, retained work, planted copies rejected
- [ ] T007 Targeted tests (cli.studio_song_launch, cli.r6_studio_song, cli.studio_song.*, governance interface index and honesty) and results recorded
