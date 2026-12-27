# Tasks: Metre and key in the variation operators

**Input**: Design documents from `specs/1507-mg-1507-experiment-runner-mg-evidence-musician-create/`
**Tests**: planted cases first (constitution Principle V). Tests are written, not run; a task that runs a test stays open with
"run deferred to the final test run".

## Phase 1: User Story 1 - Accents follow the bar (P1)

**Goal**: beats are those of each bar. **Independent Test**: `test_mutation_meter_key`, cases for metre.

- [X] T001 [US1] Write the metre cases in `tests/unit/test_mutation_meter_key.cpp`: accents, ghosts and syncopation in 6/8, a 7/8 bar before 4/4, and swing in 6/8.
- [X] T002 [US1] Add `beatTicks` and `onBeat` to `src/evolution/mutation_catalog.cpp` and use them in accent, ghost, syncopate and swing (FR-001..FR-003).

## Phase 2: User Story 2 - Scale steps follow the current key (P1)

**Goal**: new notes and chords are in the key at their place. **Independent Test**: `test_mutation_meter_key`, cases for key.

- [X] T003 [US2] Write the key cases in `tests/unit/test_mutation_meter_key.cpp`: scale operators after a change, a region across it, chord name and numeral, the pedal, two changes at one bar, a key without seven steps, a copied phrase and a moved chord across the change.
- [X] T004 [US2] Add `keyAt` to `src/evolution/mutation_catalog.cpp` and use it in every scale and chord operator (FR-004, FR-005, FR-009).

## Phase 3: User Story 3 - Old songs vary as before (P1)

**Goal**: x/4 songs with one key keep their results. **Independent Test**: `test_mutation_catalog` and the comparison case.

- [X] T005 [US3] Write the comparison case over all 66 operators in `tests/unit/test_mutation_meter_key.cpp` (FR-006), and replace the single expected version in `tests/unit/test_mutation_catalog.cpp` by the named list of version 2 operators (FR-007).
- [X] T006 [US3] Set version 2 for the changed operators in `src/evolution/mutation_catalog.cpp`.

## Phase 4: Documentation and evidence

- [X] T007 Describe the beat and key rule and remove the two old limits in `docs/lab/reference/evolution/mutation-catalog.md` (FR-008).
- [X] T008 Add the row of `test_mutation_meter_key` to `tests/test-audit.tsv`.
- [x] T009 Run the tests `test_mutation_meter_key` and `test_mutation_catalog` (quickstart.md). (2026-12-25: both Passed in gate 5, run 20261225T090138Z, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261225T090138Z/test-product.log:7426 and :3697)

## Dependencies

T001 -> T002; T003 -> T004; T005 -> T006; all before T009. MVP: all three stories, because versions and old results belong together.

## Phase 5: Convergence

- [X] T010 Add the planted case of a phrase copied over the key change to `tests/unit/test_mutation_meter_key.cpp` per spec edge case "sequence" (missing)

## Phase 6: Second review

- [X] T011 [US3] Write the cases: `tests/unit/test_mcp_evolution.cpp` (request with another catalog version, with none, and a replay that carries it) and `tests/unit/test_staged_campaign.cpp` (checkpoint with another version, with none, finished songs still exported) (FR-010, FR-011).
- [X] T012 [US3] Raise the catalog version in `include/midigenesis/evolution/mutation_catalog.h` and its expected value in `tests/unit/test_mutation_catalog.cpp`; record and check it in `src/mcp/tools/evolution_tools.cpp` and `src/evolution/staged_campaign.cpp` (FR-010, FR-011).
- [X] T013 Say in `docs/lab/reference/evolution/mutation-catalog.md` that the first set is gone, what is refused, and that 2/2 songs vary differently (FR-012).
- [X] T014 [US3] Write `tests/unit/test_mutation_recorded_songs.cpp` with ten operators and empty places for their hashes, failing while one is empty (FR-013), and add its row to `tests/test-audit.tsv`.
- [X] T015 Record the ten hashes at `c1d3f0447` with the command in the header of `tests/unit/test_mutation_recorded_songs.cpp`, never from the code of this feature. (done in 0e40aca48d, 2026-12-14: a worktree of c1d3f0447 printed the table; test_mutation_recorded_songs Passed in gate 4c, run 20261225T034316Z, and in gate 5, run 20261225T090138Z)
- [X] T016 Regenerate the tool list page, its fingerprints and the tool safety census (`tests/resources/generated/mcp/tool-catalog.md`, `tests/fixtures/mcp/interop/tools.catalog.txt`, `tests/cli/studio/toolsafety/census.golden.json`). Only `evolve.refine_keep` changes.
- [x] T017 Run `test_mcp_evolution`, `test_staged_campaign`, `test_mutation_recorded_songs` and the tests of T009. (2026-12-25: the three Passed in the same gate log, :1957, :1918 and :5770; the tests of T009 as named there)

## Phase 7: Convergence

- [x] T018 Turn test_mutation_meter_key red with the code plants planted-1507-compound-beat.patch and planted-1507-first-key.patch (outside the repository), per SC-001, SC-002 and group brief rule 4 (missing) (2026-12-24, C:/GIT/MidiGenesis-tmp/spec-handover/g6-plants-run-2026-12-24: compound-beat red in round1-test.log:153, first-key red in round9-test.log:486)

## Gate 4c review (2026-12-25)

- T015: this review read the procedure in the file's header ("TO BE RECORDED"). The table `kRecorded` below it has held all ten hashes since 0e40aca48d; only the header's wording is old.
