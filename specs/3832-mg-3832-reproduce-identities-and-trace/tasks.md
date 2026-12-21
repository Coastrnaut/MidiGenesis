# Tasks: Reproduce reports its identities, its trace and its limits (MG-3832)

**Input**: Design documents from `specs/3832-mg-3832-reproduce-identities-and-trace/`

**Tests**: one per acceptance point, under the exact ledger name, each with one run in which the old behaviour is put back.

## Phase 1: Setup

- [ ] T001 Add the new core sources (`src/CMakeLists.txt` finds them by itself) and register the check program `reproduce_identities_check` in `tests/core/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Give one set of replay settings (seed, engine mode, engine family, follow chords, drum feel, song theme, guard) to every compile of a report in `include/midigenesis/mgl/replay_report.h`

## Phase 3: User Story 1 - Three answers instead of one verdict (P1)

**Goal**: output identity, replay validity and invocation reproducibility stand apart. **Independent test**: `backlog.r8_362.ac02`, `backlog.r8_362.ac08`.

- [ ] T003 [US1] Test `backlog.r8_362.ac02` in `tests/core_standalone/reproduce_identities_check.cpp`: as recorded, other seed, stored settings replaced, plan file without a song; the song's stored content is equal before and after
- [ ] T004 [US1] Test `backlog.r8_362.ac08` in `tests/core_standalone/reproduce_identities_check.cpp`: a version recorded by a planted other build with equal notes
- [ ] T005 [US1] `identities` and `build_differences` in `src/cli/studio/studio_reproduce.cpp`

## Phase 4: User Story 2 - See what was done to the material (P1)

**Goal**: the trace survives the replay. **Independent test**: `backlog.r8_362.ac03`.

- [ ] T006 [US2] Test `backlog.r8_362.ac03` in `tests/core_standalone/reproduce_identities_check.cpp`: note counts add up, the development is named, two runs give equal traces, a fallback and a repair are named
- [ ] T007 [US2] The transform trace in `src/mgl/transform_trace.cpp`, kept by `src/mgl/replay.cpp`

## Phase 5: User Story 3 - Know what the seed covers (P1)

**Goal**: seed scope, model request and plan are named apart. **Independent test**: `backlog.r8_362.ac05`.

- [ ] T008 [US3] Test `backlog.r8_362.ac05` in `tests/core_standalone/reproduce_identities_check.cpp`: a recorded request and a typed plan, in the report and in the manifest; no folder path in the report
- [ ] T009 [US3] `seed_scope`, `model_request` and `plan_record` in `src/cli/studio/studio_reproduce.cpp`
- [ ] T010 [US3] `seedScope`, `modelRequest` and `plan` in `src/export/package.cpp`; the recorded request handed over by `src/cli/studio/studio_album_export.cpp`

## Phase 6: User Story 4 - Two kinds of difference (P2)

**Goal**: two labels on comparable inputs. **Independent test**: `backlog.r8_362.ac04`.

- [ ] T011 [US4] Test `backlog.r8_362.ac04` in `tests/core_standalone/reproduce_identities_check.cpp`: two other plans, one that does not compile, none, and the refusals (more than 16, above 1 MiB, missing file); a refusal names a file without its folder
- [ ] T012 [US4] Plan comparison in `src/mgl/replay_report.cpp` and `--other-plan` in `src/cli/studio/studio_reproduce.cpp`

## Phase 7: User Story 5 - Spread over seeds, and what it is not (P2)

**Goal**: the distribution is conditioned on the plan and replay is not called spread. **Independent test**: `backlog.r8_362.ac07`.

- [ ] T013 [US5] Test `backlog.r8_362.ac07` in `tests/core_standalone/reproduce_identities_check.cpp`: a written plan, an engine plan, one seed, the limits 1 and 64
- [ ] T014 [US5] Seed distribution in `src/mgl/replay_report.cpp` and `--seeds` (1 to 64, default 8) in `src/cli/studio/studio_reproduce.cpp`

## Phase 8: User Story 6 - The history behind the song (P2)

**Goal**: a changed lineage is found beside a same-build replay. **Independent test**: `backlog.r8_362.ac06`.

- [ ] T015 [US6] Test `backlog.r8_362.ac06` in `tests/cli/studio/reproduce/test_mg3832_lineage.cpp`: own archive, versions added since, an archive of another song, one changed value of each kind (content, parent, author, build), an unreadable archive, no archive, temporary copy removed
- [ ] T016 [US6] The check in `src/workspace/lineage_check.cpp` and `--archive` in `src/cli/studio/studio_reproduce.cpp`

## Phase 9: Polish

- [ ] T017 Output schema, examples and parameter texts of the command in `src/cli/studio/studio_reproduce.cpp`; options and entries in `docs/cli/README.md`
- [ ] T018 Run every acceptance test once with the old behaviour put back and record the results in `specs/3832-mg-3832-reproduce-identities-and-trace/quickstart.md`
- [ ] T019 Regenerate the generated references of the command line in `tests/resources/generated/reference/cli/`; test rows in `tests/test-audit.tsv`
- [ ] T020 Run the existing reproduce, export and governance tests unchanged (SC-007) and record the result in `specs/3832-mg-3832-reproduce-identities-and-trace/quickstart.md`

## Dependencies & Execution Order

T001 and T002 come first. Stories 1 to 6 follow in order, because all but US2 and US6 edit the same command file. T007 and T016 touch separate core files and can be written side by side. Phase 9 comes last.

## Implementation Strategy

Story 1 alone already ends the one combined verdict; each later story adds one entry to the report and one test.
