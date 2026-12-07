# Tasks: `studio validity critique-set write|check` (MG-927)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/critique-set-cli.md
**Tests**: requested by the spec (SC-004): core.r7_critique_set, cli.r7_critique_set, governance.r7_generator_independence

## Phase 1: Setup

- [ ] T001 Create tests/r7/validity_sets/validity_sets.cmake and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Implement the Python-compatible JSON writer (repr floats, `", "`/`": "` separators, indent=1, ensure_ascii=False, fixed-precision texts, round(x, 6), key-order scan) in include/midigenesis/analysis/py_json.h and src/analysis/py_json.cpp

## Phase 3: User Story 1 - regenerate the set (P1)

**Independent test**: write into an empty folder; the three files equal tests/r6/critique/validation_set byte for byte.

- [ ] T003 [US1] Implement the generator (pools, plan, round robin, 1,000 redraws, crit_one slots and draws, number formats, Fisher-Yates, ids) in src/analysis/critique_set.cpp with its header include/midigenesis/analysis/critique_set.h
- [ ] T004 [US1] Implement README text, counts and manifest (files in MG-701 order, set_sha256) in src/analysis/critique_set.cpp
- [ ] T005 [US1] Add `validity critique-set write` (params facts, templates, out, overwrite; result per contract; writeOutput refusal rules) in src/cli/studio_validity_sets.cpp and register it in src/cli/studio_core.h and src/cli/studio_commands.cpp
- [ ] T006 [US1] core test mode `write` (byte equality with the committed files) in tests/r7/validity_sets/critique_set_check.cpp

## Phase 4: User Story 2 - check a set folder (P1)

**Independent test**: committed folder gives matches; each planted copy gives differs with the Python problem text.

- [ ] T007 [US2] Implement the check (line diff with statement id, manifest hashes, crit_statement_problems rules with Python wording) in src/analysis/critique_set.cpp
- [ ] T008 [US2] Add `validity critique-set check` (params set, templates) in src/cli/studio_validity_sets.cpp
- [ ] T009 [US2] core test mode `check` with the 9 planted data defects of the Python self-test in tests/r7/validity_sets/critique_set_check.cpp
- [ ] T010 [US2] cli test through midigenesis_ws: write byte equality, check matches, a planted copy differs, an existing output refused (exit 7), a missing file (exit 3) in tests/r7/validity_sets/critique_set_cli.cmake

## Phase 5: User Story 3 - independence (P1)

**Independent test**: the governance check passes on the real sources and reports both planted dependencies.

- [ ] T011 [US3] Write the list-driven cmake -P check (transitive include graph, forbidden symbols, self-test plantings) in tests/governance/r7_generator_independence.cmake with one list line for MG-927 (critique_set.cpp/.h, py_json.cpp/.h)
- [ ] T012 [US3] Register governance.r7_generator_independence in tests/r7/validity_sets/validity_sets.cmake

## Phase 6: Polish

- [ ] T013 Regenerate the catalog page docs/lab/reference/cli/command-catalog.md and the client wrapper block of scripts/experiments/studio.py (cmake -DCLASS=catalogs -P cmake/goldens_update.cmake)
- [ ] T014 Write specs/927-mg-927-studio-validity-critique-set/equivalence.md (inputs D/P, per-file verdicts, planted-case verdicts old vs new)
- [ ] T015 Build and run `ctest -R "^(core\.r7_critique_set|cli\.r7_critique_set|governance\.r7_generator_independence)$"` plus governance/docs and catalog tests through the build token

## Dependencies

T001, T002 -> T003 -> T004 -> T005/T006; T007 after T004; T008 after T005, T007; T009, T010 after T008; T011 independent
(parallel with T003); T013 after T005 and T008; T014, T015 last.

## Parallel examples

T011 alongside T003-T004 (different files). T006 and T010 once their commands exist.

## Implementation strategy

MVP = US1 (write reproduces the set). Then US2 check, US3 governance, then catalog regeneration and evidence.
