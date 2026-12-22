# Tasks: MG-3066 Time budget for `studio validity metamorphic`

**Input**: Design documents from `specs/3066-mg-3066-additions-mg-722-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/time-budget.md

**Tests**: requested (acceptance test with planted fault "budget ignored").

## Phase 1: Setup

- [X] T001 Read cmdMetamorphic and metamorphicCatalog in src/cli/studio/studio_validity.cpp and the existing tests tests/cli/studio/validity/*.cmake; confirm no existing test or golden sets `max_seconds`

## Phase 2: Foundational

- [X] T002 Declare `void setValidityElapsedForTest(std::function<double()> elapsedSeconds)` (empty function removes it) in src/cli/studio/studio_core.h next to setScriptProbeForTest, defined in src/cli/studio/studio_validity.cpp; default source is std::chrono::steady_clock from the census start

## Phase 3: User Story 1 - census stops at its budget (P1)

**Goal**: pairs after the budget are skipped with `time_budget`; outcome `incomplete`. **Independent test**: test time source stops after k pairs.

- [X] T003 [US1] Parse `max_seconds` with parseCount (range "0..86400", code `max_seconds` -> studio.usage.max_seconds, exit 2) in cmdMetamorphic, src/cli/studio/studio_validity.cpp
- [X] T004 [US1] In the pair loop, after the existing skip checks and before runProperty, stop when elapsed >= max_seconds: that pair and all later runnable pairs go to `skipped` as `{metric, relation, reason: "time_budget"}` in run order; count them in pairs_not_run (other skip reasons are not counted)
- [X] T005 [US1] Add `time_budget {max_seconds, stopped, pairs_not_run}` to the result only when the option is given; outcome: violations first, else `incomplete` when pairs_not_run > 0 (src/cli/studio/studio_validity.cpp)
- [X] T006 [US1] Catalog: add the `max_seconds` parameter ("whole seconds 0..86400; pairs not started in time are skipped with reason time_budget") and the optional `time_budget` output object to metamorphicCatalog, plus one example (`--max-seconds 0`, exit 0, outcome incomplete)
- [X] T007 [US1] Acceptance check tests/cli/studio/validity/validity_budget_check.cpp (mg_core_tests program `validity_budget_check`): (a) test time source 0 for the first 3 pair checks then 1e9 with `--max-seconds 5` on two metrics x all relations -> exactly 3 runs, the rest skipped `time_budget`, stopped true, outcome incomplete; (b) `--max-seconds 0` -> 0 runs, outcome incomplete; (c) `--max-seconds 86400` -> same runs/outcome as without the option, stopped false, pairs_not_run 0; (d) canary with a budget stopping after the first (violating) pair -> outcome violations; (e) `--max-seconds 86401` and `-1` -> exit 2 studio.usage.max_seconds; register `backlog.mg3066.ac01_max_seconds_incomplete` in tests/cli/CMakeLists.txt (PASS_REGULAR_EXPRESSION "validity_budget_check: OK", TIMEOUT 600)

## Phase 4: User Story 2 - unchanged without the option (P1)

- [X] T008 [US2] In validity_budget_check: without the option two runs are byte-identical and contain no `time_budget` key; the existing cli.r6_validity_* tests pass unchanged

## Phase 5: Polish

- [X] T009 Regenerate the catalogs with their tool (`cmake -DCLASS=catalogs -DREASON=... -P cmake/goldens_update.cmake`, or the catalog_check docs/cli_reference --write modes) and commit tests/resources/generated/reference/cli/command-catalog.md and cli-reference.md
- [X] T010 Document `--max-seconds` in the validity section of docs/cli/README.md
- [X] T011 Governance rows: honesty reason for the new PASS_REGULAR_EXPRESSION driver (tests/r6/end_user_paths/honesty-reasons.json) if required, core-step dropped row if the core filter drops the test, interface index regenerated if needed
- [X] T012 Build mg_core_tests and run `backlog.mg3066.ac01_max_seconds_incomplete`, `cli.r6_validity_.*`, `core.r6_studio_catalog_schema`, `core.r6_studio_options`, `governance.r6_studio_catalog_docs`, `governance.r6_studio_cli_reference`, `governance.(interface_index|r6_test_honesty)`; planted fault (budget ignored) fails (a)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007/T008 -> T009-T012. All code tasks share studio_validity.cpp (sequential).

## Parallel examples

- T010 (docs) can run beside T007 (test file).

## Implementation strategy

MVP = US1 (T003-T007); US2 is a regression guard; polish regenerates catalogs and docs.
