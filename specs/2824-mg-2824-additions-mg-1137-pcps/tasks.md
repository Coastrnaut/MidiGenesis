# Tasks: auto log --run compatibility (MG-2824)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder.

## Phase 1: Setup

- [X] T001 Keep RESUME.md current in specs/2824-mg-2824-additions-mg-1137-pcps/RESUME.md

## Phase 2: Foundational

- [X] T002 Create tests/cli/studio/auto_album/auto_log_run_compat.cmake (cmake_minimum_required 3.25; inputs -DWS -DFIXTURES -DROOT -DWORK; helpers as in auto_log_album_run.cmake; import main-01; auto run offline --plan main-01 = song run 1)
- [X] T003 Register CTest cli.auto_log_run_compat (TIMEOUT 900, exit code only) after cli.auto_log_album_reload in tests/cli/CMakeLists.txt

## Phase 3: User Story 1 - before/after bytes (P1)

- [X] T004 [US1] In tests/cli/studio/auto_album/auto_log_run_compat.cmake capture auto log --run 1 with --json (J0) and without (T0), both non-empty; run auto album clean-4 offline; capture J1, T1; fail unless J0 == J1 and T0 == T1

## Phase 4: User Story 2 - dedicated album route (P1)

- [X] T005 [US2] In tests/cli/studio/auto_album/auto_log_run_compat.cmake assert auto log --album-run 1: exit 0, album_run ON, one album_stop, no run_end; auto log --run 1 (J1): no album_run member, no album_stop, at least one run_end
- [X] T006 [US2] In tests/cli/studio/auto_album/auto_log_run_compat.cmake assert the studio --help --json catalogue row "auto log" lists run and album_run in params_schema properties and its required list names neither

## Phase 5: Polish

- [X] T007 Run cmake-script-policy and cli.auto_log_run_compat through the test token
- [X] T008 Delete RESUME.md in the last commit of this id

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007 → T008 (one file; no [P]).

## Implementation strategy

US1 first (MVP), US2 in the same script.
