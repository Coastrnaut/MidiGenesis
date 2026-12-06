# Tasks: Validity studio commands: metamorphic, levels and matrix (MG-722)

**Input**: specs/722-mg-722-validity-studio-commands-metamorphic-levels-and/ (spec, plan, data-model, contracts/validity-commands.md)
**Tests**: requested (cli.r6_validity_metamorphic, cli.r6_validity_outcomes, cli.r6_validity_batch)

## Phase 1: Setup

- [X] T001 Create the test folder tests/cli/studio/validity/ and register the three tests in tests/cli/CMakeLists.txt (cmake -P through midigenesis_ws, PASS_REGULAR_EXPRESSION "<name>: OK", TIMEOUT 600, Qt PATH environment)

## Phase 2: Foundational

- [X] T002 Add `MetricUnderTest canaryMetric()` (id `canary.mean_pitch`, invariant under transpose, tolerance 1e-9) to include/midigenesis/analysis/metamorphic_harness.h and src/analysis/metamorphic_harness.cpp (Qt-free)
- [X] T003 Declare `addValidityCommands(Registry&)` in src/cli/studio_core.h, call it from addBuiltinCommands in src/cli/studio_commands.cpp, and copy `--metrics`, `--relation`, `--component`, `--cases`, `--construct`, `--levels` into params in src/cli/studio_core.cpp

## Phase 3: User Story 1 - metamorphic census (P1)

**Independent test**: cli.r6_validity_metamorphic

- [X] T004 [US1] Write tests/cli/studio/validity/r6_validity_metamorphic.cmake: canary with --out (exit 0, outcome violations, 3 files named in the row exist), two registered metrics x transpose 20 cases (exit 0, outcome pass), each run twice byte-identical, no --out keeps the record inline, transcript.log
- [X] T005 [US1] Implement `validity metamorphic` in src/cli/studio_validity.cpp: list parsing (comma split, trim, dedupe, `all`, empty list = studio.usage.*), registry/key ordering, audio skips only when requested by name, runProperty per pair, counterexample files `<metric>__<relation>.{mgl,mid,json}` (":" -> "_") through writeOutput, outcome rules (violations > incomplete > pass; known-change/undeclared not checkable, invariant/equivariant with 0 checked cases incomplete), manifest `midigenesis.r6.validity_manifest.v1`, catalog record

## Phase 4: User Story 2 - levels and matrix tables (P1)

**Independent test**: cli.r6_validity_outcomes (levels/matrix part)

- [X] T006 [US2] Implement `validity levels` in src/cli/studio_validity.cpp: plantConstruct per construct and level, label consistency (output sha256 = piece sha256, level 0 unchanged, planted = round half up of level x eligible / 5, motif_recurrence min(level, eligible)), `no_eligible_units` inapplicable rows, pieces/song tables, catalog record
- [X] T007 [US2] Implement `validity matrix` in src/cli/studio_validity.cpp: columns, head piece row, song row (mean over pieces, null when all unknown), unknown count, catalog record

## Phase 5: User Story 3 - batch and outcomes (P2)

- [X] T008 [US3] Write tests/cli/studio/validity/r6_validity_outcomes.cmake: usage errors exit 2 (unknown metric/relation/component/construct, cases 0 and 10001 and x, level 6, empty list, --metrics with canary, levels without song), missing input exit 3, unparsable input exit 4, levels and matrix on a fixture song twice byte-identical with outcome pass, source scan for network/process/provider headers, side effect read, transcript.log
- [X] T009 [US3] Write tests/cli/studio/validity/r6_validity_batch.cmake: 2 x 2 batch gives 4 rows in registry/key order regardless of typed order; --request file equals the word form byte for byte, transcript.log

## Phase 6: Polish

- [X] T010 Add coverage-map rows for the three commands to tests/cli/studio/audit/coverage-map.json, regenerate docs/lab/reference/cli/command-catalog.md, the studio action audit and count markers
- [X] T011 Build, run `ctest -R "^cli\.r6_validity_"` and `^(governance|docs)\.`; record evidence logs

## Dependencies

T001-T003 before stories; US1, US2, US3 share src/cli/studio_validity.cpp (sequential); T010 after T005-T007.
