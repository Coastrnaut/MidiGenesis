# Tasks: Sanitizer runs, exact-candidate platform matrix, dependency review and walkthrough record (MG-1094)

**Input**: `specs/1094-mg-1094-sanitizers-platform-matrix-review/` (spec, plan, research, data-model, contracts, quickstart)
**Tests**: required by the spec (FR-004..FR-007, SC-001..SC-005).
Build and CI files (`cmake/`, `.github/workflows/`) are F27 files changed on this feature's request, in S3 order after MG-1014.

## Phase 1: Setup

- [ ] T001 Merge current main; confirm MG-1092, MG-1093 and MG-1014 are recorded and list their stress, path and concurrency test names into `tests/reliability/sanitize_set.txt` with the MGL/SMF fuzz, malformed-input and core generator determinism tests (one CTest name per line)
- [ ] T002 [P] Create `tests/reliability/sanitizer_suppressions.txt` with only a header line (`library report_id reason`) and a comment that product code (`src/`, `include/`) is never suppressed

## Phase 2: Foundational

- [ ] T003 Add `MIDIGENESIS_SANITIZE` (empty, `address`, `thread`) to `cmake/MidiGenesisCompilerFlags.cmake`: GCC/Clang `-fsanitize=address,undefined -fno-omit-frame-pointer` or `-fsanitize=thread`, MSVC `/fsanitize=address` (refuse `thread` on MSVC); `message(FATAL_ERROR)` when set with `CMAKE_BUILD_TYPE=Release` or a gate preset (FR-001)
- [ ] T004 Add the `sanitize` label to every test in `tests/reliability/sanitize_set.txt` from the CMake files that register them (labels only, no test changes)

## Phase 3: User Story 1 - Sanitizer runs with an honest scope (P1)

**Independent test**: `ctest -L sanitize` passes on `linux-clang-debug` with `-DMIDIGENESIS_SANITIZE=address`; `reliability.planted_asan` is caught.

- [ ] T005 [P] [US1] Add the test-only target `tests/reliability/planted_asan/planted_asan.cpp` (one heap use-after-free) and its CMake, built only when `MIDIGENESIS_SANITIZE=address`, registered as `reliability.planted_asan` with `WILL_FAIL TRUE` and never linked into product targets (FR-006)
- [ ] T006 [US1] Add jobs to `.github/workflows/linux-ci.yml` (on `workflow_dispatch` and the candidate commit only): linux-gcc and linux-clang Debug ASan+UBSan running `ctest -L sanitize`, linux-clang TSan running the workspace concurrency test; `UBSAN_OPTIONS=halt_on_error=1`; logs uploaded as artifacts; a cancelled shard is reported `not run` (FR-002)
- [ ] T007 [US1] Add a manual (`workflow_dispatch`) MSVC ASan job to `.github/workflows/windows-ci.yml`; on configure or link failure with Qt it uploads the error log and the record says `not supported` (FR-003)
- [ ] T008 [US1] Write `tools/repo_check/checks/candidate_matrix.cpp` per `contracts/candidate-matrix.md` (sanitizer part): `cell-missing` (every sanitizer x toolchain row present, `state` in `run`/`not supported`/`not run`), `cell-no-log` (`log` required for `run`, `reason` required otherwise), `suppression-invalid` (entry needs library, report id and reason; never `src/` or `include/`), `set-missing` (listed test unknown or unlabeled when `--tests` is given) (FR-004, FR-005)

## Phase 4: User Story 2 - Exact candidate on every declared toolchain (P1)

**Independent test**: the self-test planted with a row from another commit, an undeclared skip and an identity claim gets three findings.

- [ ] T009 [US2] Extend `candidate_matrix.cpp`: `row-commit` (all rows name the same 40-hex commit), `undeclared-skip` (a skipped test not in the declared-difference section with a reason), `identity-claim` (a cross-host identity claim not backed by a registered cross-host identity test) (FR-007)
- [ ] T010 [P] [US2] Add `tests/repo_check/fixtures/candidate_matrix/` (one clean set and one planted set per finding) and register `governance.r8_candidate_matrix_selftest`, plus `governance.r8_candidate_matrix` over `docs/lab/engineering/release/r8-candidate/` and `governance.r8_sanitize_set` over the set file

## Phase 5: User Story 3 - Dependency, licence and walkthrough record (P2)

**Independent test**: `review.md` names the candidate, three check results and a walkthrough line in an allowed state.

- [ ] T011 [US3] Extend `candidate_matrix.cpp`: `review-missing` (each of `governance.sbom`, `governance.qt_attribution`, `governance.distribution` has a result and log for the candidate commit) and `walkthrough-state` (`observed <who> <date> <notes>` with `who` not the author, or `not evaluated`) (FR-008, FR-009)
- [ ] T012 [US3] On the candidate: fill `docs/lab/engineering/release/r8-candidate/{sanitizers.tsv,platform-matrix.tsv,review.md}` from the CI runs (Windows, Linux GCC, Linux Clang, macOS), the dependency checks and the walkthrough state (`not evaluated` unless the owner or another person did it); never write `observed` from an agent

## Phase 6: Polish

- [ ] T013 Confirm no job or record step reads or writes the frozen bin-root, the freeze worktree, reserve-build binaries or run folders, and none runs during a quiet window (FR-010); build Release and run `^(governance|docs)\.` plus `governance.r8_candidate_matrix*` through the test token

## Dependencies

T001-T004 before all stories; US1 (T005-T008) before US2 (T009-T010, same check file); US3 (T011-T012) after T009; T012 needs the candidate commit and green CI; T013 last.

## Parallel examples

T002 beside T001; T005 beside T006/T007; T010 fixtures beside T009.

## Implementation strategy

MVP is US1 (option, labels, jobs, planted defect, sanitizer part of the check). US2 and US3 add the matrix and review parts, filled on the candidate.
