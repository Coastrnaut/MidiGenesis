# Tasks: Property-based schema fuzzing with an independent oracle (MG-698)

**Input**: spec.md, plan.md, data-model.md, contracts/toolsafety-fuzz.md, quickstart.md
**Tests**: requested (test-first): core.r6_schema_fuzz, cli.r6_toolsafety_fuzz, governance.r6_fuzz_oracle_selftest

## Phase 1: Setup

- [x] T001 Create tests/r6/toolsafety/fuzz/fuzz.cmake (included from tests/CMakeLists.txt) registering core.r6_schema_fuzz, governance.r6_fuzz_oracle_selftest (mg_core_tests program r6_schema_fuzz_check from fuzz_check.cpp) and cli.r6_toolsafety_fuzz (midigenesis_ws, golden summary)

## Phase 2: Foundational

- [x] T002 Declare `FuzzOptions` (tools, perTool, seed, plantedValidator seam), `runSchemaFuzz`, `oracleValid`, `oracleTextValid` and `oracleSelfTest` in src/cli/studio_toolsafety.h; register `toolsafety fuzz` from the toolsafety group

## Phase 3: User Story 2 - The oracle is checked by itself (P1)

- [x] T003 [US2] Write tests/r6/toolsafety/fuzz/oracle-selftest.json (`mg.toolsafety.oracle_selftest` v1, hand-labelled cases for every keyword plus duplicate keys and non-UTF-8 text) and mode `oracle_selftest` of tests/r6/toolsafety/fuzz/fuzz_check.cpp (all labels match; a flipped label fails)
- [x] T004 [US2] Implement the independent oracle in src/mcp/studio/studio_toolsafety_oracle.cpp (keyword definitions only; header states independence)

## Phase 4: User Story 1 - Fuzz every tool schema on both paths (P1)

- [x] T005 [US1] Write mode `fuzz` of fuzz_check.cpp: seed 20261203, N 40: 0 false passes on both paths, every applicable class for every tool, byte-identical reruns, extra fields rejected on both paths, bad options exit 2
- [x] T006 [US1] Implement the generator, both paths (McpServer text lines over recording handlers; runToolLoop with a scripted mock over the role-offered tools), the report and `toolsafety fuzz` in src/mcp/studio/studio_toolsafety_fuzz.cpp

## Phase 5: User Story 3 - Disagreements shrink (P2)

- [x] T007 [US3] Extend mode `fuzz` with the planted validator (maxLength ignored): at least one disagreement whose shrunk input is no larger and still disagrees
- [x] T008 [US3] Implement the shrinker and the planted path hook in src/mcp/studio/studio_toolsafety_fuzz.cpp

## Phase 6: Polish

- [x] T009 Golden summary tests/r6/toolsafety/fuzz/fuzz-summary.golden.json and mode `cli` comparing midigenesis_ws output with it
- [x] T010 Coverage map, regenerated studio action audit and command catalog (docs/lab/reference/cli/)
- [x] T011 Run the three named tests, write .autonomy/evidence/MG-698/; checklists 0 unchecked

## Dependencies

T001-T002 first; US2 (oracle) before US1 (comparisons use it); US3 after US1.
