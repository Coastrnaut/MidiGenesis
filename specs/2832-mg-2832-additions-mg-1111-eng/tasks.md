# Tasks: Persisted album handoff (MG-2832)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder.

## Phase 1: Setup

- [ ] T001 Keep RESUME.md current in specs/2832-mg-2832-additions-mg-1111-eng/RESUME.md

## Phase 2: Foundational

- [ ] T002 Create tests/cli/studio/auto_album/auto_album_persisted_handoff.cmake (cmake_minimum_required 3.25; inputs -DWS -DFIXTURES -DROOT -DWORK; run/expect helpers as in auto_album_saves_album.cmake; import main-01 into a fresh project)
- [ ] T003 Register CTest cli.auto_album_persisted_handoff (PASS_REGULAR_EXPRESSION "auto_album_persisted_handoff: OK", TIMEOUT 900) after cli.auto_log_album_run in tests/cli/CMakeLists.txt, and add the script to the cmake-scripts list in tests/r6/end_user_paths/honesty-reasons.json

## Phase 3: User Story 1 - later commands read T1 (P1)

- [ ] T004 [US1] In tests/cli/studio/auto_album/auto_album_persisted_handoff.cmake run clean-4 offline (seed 1, fixed clock, max_iterations 2), take T1 = result.album.revision; run album duplicates/check/export --album T1 as separate processes; assert exit 0, token T1, check and duplicates versions = export track_sources versions (4 tracks)
- [ ] T005 [US1] In tests/cli/studio/auto_album/auto_album_persisted_handoff.cmake copy the project folder after the run and assert album duplicates --album T1 there gives the same result.report text; assert an unknown token exits 2

## Phase 4: User Story 2 - a later run does not move T1 (P1)

- [ ] T006 [US2] In tests/cli/studio/auto_album/auto_album_persisted_handoff.cmake run auto album again; assert T2 != T1, duplicates with no option names T2, and --album T1 names T1 with the same report text and versions

## Phase 5: Polish

- [ ] T007 Run the cmake-script-policy and test-honesty checks and cli.auto_album_persisted_handoff through the test token
- [ ] T008 Delete RESUME.md in the last commit of this id

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007 → T008 (one file; no [P]).

## Implementation strategy

US1 first (MVP), US2 in the same script.
