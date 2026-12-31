# Tasks: The key is shown by its name, not by a number

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md

**Tests**: first, in their own commit, before the code. A box is ticked only from a build or test log that is named beside it.

## Phase 1: Setup

- [x] T001 (a lookup; independent reader: true at d39f6cf120, C:/GIT/MidiGenesis-tmp/closeout/reads-5358.md, sha256 0ab70b2103, read at 186d882cd6; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt) Look up on the branch point that the three texts are still as in plan.md: src/workspace/three_list_diff.cpp, src/analysis/notation_correction.cpp, src/cli/recipes_cli.cpp

## Phase 2: Tests for both stories (before the code)

- [ ] T002 [US1] In tests/generators/CMakeLists.txt: `cli.recipes_show` expects `key C major`; new `cli.recipes_show_key.rock`, `.lofi`, `.rnb`, `.trap` expect `key E major`, `key F major`, `key Eb major`, `key C# minor`; new `cli.recipes_show_json_key` expects `"tonic": 3` (FR-003, FR-005)
- [ ] T003 [US2] Write tests/core_standalone/mg5358_key_by_name_check.cpp, cases `compare` and `correct`, all 12 notes in major and minor and one other scale (FR-001, FR-002, FR-004)
- [ ] T004 [US2] Register `core.mg5358.key_by_name.compare` and `.correct` in tests/core/CMakeLists.txt
- [ ] T005 Add a row for each new test to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: User Story 1 - A recipe's key can be read (P1)

- [ ] T006 [US1] `cmdShow` in src/cli/recipes_cli.cpp prints the key's name; the `--json` branch stays (FR-003, FR-004)

## Phase 4: User Story 2 - The comparison and the correction name the key (P2)

- [ ] T007 [P] [US2] `keyText` in src/workspace/three_list_diff.cpp gives name and scale (FR-001, FR-004)
- [ ] T008 [P] [US2] The opening key line in src/analysis/notation_correction.cpp gives name and scale without "tonic" (FR-002, FR-004)

## Phase 5: Proof (on the lead's word)

- [ ] T009 Build the test commit alone: the tests of T002 (without the JSON one) and T003 are red; keep the log
- [ ] T010 Build the tip and run quickstart.md step 1: all green; keep the log

## Dependencies

- T002 to T005 before T006 to T008. T006, T007 and T008 don't depend on each other. T009 and T010 need a build.
- Smallest useful part: User Story 1 (T002, T005, T006).
