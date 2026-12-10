# Tasks: MG-1035 Minimal native fixtures replacing the recorded entry archives (F25)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/checks.md, quickstart.md
**Tests**: requested by the spec (every AC has a named test).

## Phase 1: Setup

- [x] T001 Create `tests/fixtures/native/` and the evidence folder `specs/1035-mg-1035-minimal-c-fixtures-replacing-23/evidence/`; record the archive/registry/manifest/pins baseline hashes for the no-change proof in `evidence/changed-files.txt`

## Phase 2: Foundational

- [x] T002 Write the one-time generator `tests/fixtures/native/gen_fixture_data.cmake` (folder -> raw-string `.inc`, binary exact, literal pieces under 16 KB) and generate `tests/fixtures/native/e07_fixture_data.inc` from the E07 archive extracted into the build tree (`<build>/r6-recorded/e07`) plus the tracked `tests/r6/e07/recorded/manifest.json`
- [x] T003 Write the writer program `tests/fixtures/native/e07_fixture.cpp` (`mg_core_tests r8_e07_fixture <out> [--mutant lost-note] [--fault-after N]`; removes `<out>` first; on failure removes `<out>` and exits 1; usage errors exit 2) and declare it with `mg_test_program` in `tests/fixtures/native/native_fixtures.cmake`, included from `tests/repo_check/batches/r8-g8.cmake`

## Phase 3: User Story 1 - history proof (P1)

Independent test: `governance.r8_recorded_history` prints `recorded history: OK 23 archives`; its self-test catches `MISSING` and `HASH`.

- [x] T004 [P] [US1] Write `tests/governance/r8/recorded_history.cmake` (per row: `git cat-file` blob at `906c105f8` sha256 and size; `cmake -E tar tf` path set vs `git ls-tree -r --name-only 906c105f8^ -- tests/r6/eNN/recorded/` minus `manifest.json`; manifest object id at the parent vs HEAD; words `MISSING`, `HASH`, `PATHS`, `MANIFEST`; `SKIP history not available` on a shallow clone; self-test with 2 planted rows)
- [x] T005 [US1] Register `governance.r8_recorded_history` (SKIP_REGULAR_EXPRESSION for the skip line) and `governance.r8_recorded_history_selftest` in `tests/repo_check/batches/r8-g8.cmake`; save the per-entry output to `evidence/history.txt`

## Phase 4: User Story 2 - native pilot run and mutant (P1)

Independent test: `research.r8_e07_native` passes on the native folder; `research.r8_e07_native_mutant` passes because E07 fails on E07-212.

- [x] T006 [US2] Write `tests/fixtures/native/e07_native.cmake` (MODE=base: write, compare every file's sha256 with the tracked manifest and the manifest bytes, run `r6_e07 --recorded`; MODE=mutant: expect E07 exit != 0, a `FAIL E07-212` line and no hash failure)
- [x] T007 [US2] Register `research.r8_e07_native` and `research.r8_e07_native_mutant` in `tests/fixtures/native/native_fixtures.cmake` with the same evidence/src/python arguments as `research.r6_e07`; save outputs to `evidence/native-run.txt` and `evidence/mutant.txt`
- [x] T008 [US2] Write `tests/fixtures/native/mutation_groups.cmake` (reads `specs/978-*/evidence/test_e07.mutation-cases.txt`; per case the `--case-alias` names plus the default case set; `MISSING <case> <file>`; `e07 mutation groups: OK <g> groups, <c> cases`) and register `governance.r8_e07_mutation_groups`; save `evidence/mutation-groups.txt`

## Phase 5: User Story 3 - faults (P2)

Independent test: `governance.r8_native_fixture_faults` prints `native fixture faults: OK (3 cases)`.

- [x] T009 [US3] Write `tests/fixtures/native/faults.cmake` (fault after 3 files -> exit != 0 and no folder; base minus one blob -> E07 exit != 0; base run has E07-227 and E07-240 passing) and register `governance.r8_native_fixture_faults`; save `evidence/faults.txt` (done in `tests/fixtures/native/e07_native.cmake` MODE=faults, registered as governance.r8_native_fixture_faults; one driver file instead of a separate faults.cmake)

## Phase 6: User Story 4 - cost (P3)

- [x] T010 [US4] Write `tests/fixtures/native/cost.cmake` (5 samples each: archive extraction and native writing into fresh folders; wall ms, disk bytes, source bytes, E07 verdict of each form) and record `evidence/cost-samples.tsv`

## Phase 7: Polish

- [x] T011 Record `evidence/retirement-mapping.tsv` (E07 `proposed`, prune at X06) and `evidence/open-entries.tsv` (22 entries with bytes, files, reason)
- [x] T012 Build, run the targeted tests (the six new tests, `research.r6_e07`, `research.r6_e07_dry_run`, `^(governance|docs)\.`) through the test token; save `evidence/targeted-tests.txt`
- [x] T013 Changed-files proof: `git diff --stat` of the feature against its start shows no change under `tests/r6/e*/recorded*`, `tests/r6/recorded-archives.json`, `tests/fixtures/pins-manifest.json`, `tests/governance/dispositions.json`; append to `evidence/changed-files.txt`

## Dependencies

T001 -> T002 -> T003 -> (T006, T008, T009, T010); T004 -> T005 independent of the writer; T011..T013 last.
Parallel: T004 beside T002/T003 (different files).

## Implementation strategy

MVP: US1 (history proof) plus US2 (native run and mutant); then faults, cost, polish.

## Phase 8: Convergence

- [ ] T014 Align SC-007 with FR-009 (allowed: appended pins-manifest rules and rows and one spec_readers.json reader for the feature's own new files) and regenerate evidence/changed-files-final.txt with a per-file diff proof that no existing rule, row or reader changed per SC-007 (partial)
