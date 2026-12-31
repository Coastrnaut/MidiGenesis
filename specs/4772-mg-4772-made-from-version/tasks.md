# Tasks: A sent song can say which version it was made from (MG-4772)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [contracts/made-from.md](contracts/made-from.md)

A task is ticked only from a build or test log. Nothing is built on this branch before the shared build.

## Phase 1: Setup

- [ ] T001 Add the song route tests to `tests/cli/studio/reports/reports.cmake` and the album test to the Qt test suite

## Phase 2: Foundational (blocks all stories)

- [ ] T002 Share the plan comparison of MG-4737 between two stored versions in `src/workspace/changed_since_draft.cpp`
- [ ] T003 The song check in `include/midigenesis/workspace/made_from.h` and `src/workspace/made_from.cpp`: find the version among the last 1000, compare content hashes, refuse with both versions and what would be lost
- [ ] T004 The album check in the same files, with the changed tracks and settings

## Phase 3: User Story 1 - an old score with a fresh token is refused (P1)

**Goal**: scores. **Independent test**: `ctest -R "^cli\.mg4772\.(command|propose)$"`

- [ ] T005 [US1] Test `command` in `tests/cli/studio/reports/made_from_check.cpp`: `change.commit` and `change.stage` with an old, the current, an unknown and an undone version
- [ ] T006 [US1] Test `propose` in `tests/cli/studio/reports/made_from_check.cpp`: `song.propose` through the MCP server
- [ ] T019 [US1] Test `named` in the same file: only two notes deleted, only the tempo, only a chord and a lock, only the title changed
- [ ] T007 [US1] `madeFrom` in `src/workspace/commands.cpp`, refused without `score`
- [ ] T008 [US1] `made_from` in `src/mcp/tools/song_workspace_tools.cpp`, with its description, refused without `score`

## Phase 4: User Story 2 - an old plan or album is refused (P2)

**Goal**: plans and albums. **Independent test**: `ctest -R "^cli\.mg4772\.(plan|compile)$|mg4772_ws_album"`

- [ ] T009 [US2] Tests `plan` and `compile` in `tests/cli/studio/reports/made_from_check.cpp`, with the preview
- [ ] T010 [US2] Test of `midigenesis_ws album set` in `tests/workspace_qt/test_mg4772_ws_album.cpp`
- [ ] T011 [US2] `--made-from` of `studio plan apply` in `src/cli/studio/studio_plan.cpp` and `src/cli/studio/studio_core.cpp`
- [ ] T012 [US2] `made_from` of `mgl.compile_candidate` in `src/mcp/tools/authoring_tools.cpp`
- [ ] T013 [US2] `--made-from` of `album set` in `src/cli_ws/ws_cli.cpp`

## Phase 5: User Story 3 - nothing changes for others (P1)

**Independent test**: the existing suites of the six routes

- [ ] T014 [US3] In every test of T005, T006, T009 and T010: the same old content without the argument is taken as before, with the same content hash

## Phase 6: Polish

- [ ] T015 Say it in `docs/cli/README.md` and in the usage texts
- [ ] T016 One planted fault per route (patch files outside the repository) turns that route's test red; taken back, green
- [ ] T017 Run the existing suites of the routes and the product guards
- [ ] T018 Renew the generated lists in a separate last commit

## Dependencies

T001 to T004 before the stories. US1 and US2 are independent; US3 is checked inside their tests. T015 to T018 last.

## Parallel opportunities

T007/T008 and T011/T012/T013 touch different files.

## Implementation strategy

US1 alone is useful: it stops the loss seen in R274. US2 follows with the same check.
