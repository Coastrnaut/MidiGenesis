# Tasks: Album run log reload (MG-2833)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder.

## Phase 1: Setup

- [ ] T001 Keep RESUME.md current in specs/2833-mg-2833-additions-mg-1137-eng/RESUME.md

## Phase 2: Foundational

- [ ] T002 Create tests/cli/studio/auto_album/auto_log_album_reload.cmake (cmake_minimum_required 3.25; inputs -DWS -DFIXTURES -DROOT -DWORK; helpers as in auto_log_album_run.cmake; import main-01; clean-4 offline run)
- [ ] T003 Register CTest cli.auto_log_album_reload (TIMEOUT 900, exit code only like its siblings) after cli.auto_album_persisted_handoff in tests/cli/CMakeLists.txt

## Phase 3: User Story 1 - reload by the persisted run id (P1)

- [ ] T004 [US1] In tests/cli/studio/auto_album/auto_log_album_reload.cmake read auto log --album-run <printed run> right after the run (L0 records text, K0 step kinds; album_check >= 1, album_stop = 1)
- [ ] T005 [US1] In tests/cli/studio/auto_album/auto_log_album_reload.cmake take N from studio album record (exactly one place of kind run, name auto-album/run-N), check studio branch list has that branch and N equals the printed run
- [ ] T006 [US1] In tests/cli/studio/auto_album/auto_log_album_reload.cmake copy the project folder; on the copy read auto log --album-run N (chain intact, records = L0, kinds = K0), auto album-status --album-run N (album id = the record's), and N + 1 (exit 5 orch.auto.run_unknown); then read the original again (records = L0)

## Phase 4: Polish

- [ ] T007 Run cmake-script-policy and cli.auto_log_album_reload through the test token
- [ ] T008 Delete RESUME.md in the last commit of this id

## Dependencies

T002 → T003 → T004 → T005 → T006 → T007 → T008 (one file; no [P]).

## Implementation strategy

One story; MVP is the whole script.
