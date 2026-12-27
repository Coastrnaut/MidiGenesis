# Tasks: MG-3024 Strategy response (flat flag)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/preview-response.md

**Tests**: required; feature regex `^backlog\.mg_3024\.ac01_(flat_response_flagged|planted)$`; regression regex `^(core\.strategy_browser|cli\.strategies_|cli\.preview_fit|cli\.preview_response)$`.

## Phase 1: Setup

- [X] T001 Declare in `include/midigenesis/generators/strategy_browser.h`: `kStrategyResponseSchema`, `ResponseLine`, `StrategyResponse`, `strategyResponse`, `strategyResponseJson`, `validateStrategyResponse` (plan.md); outcome values "changed | unchanged | single_value | failed | by_design", verdict values "flat | responsive | unknown"

## Phase 2: Foundational

- [X] T002 Implement `strategyResponse` in `src/generators/strategy_browser.cpp`: refuse an unknown or disabled id with the preview's codes; default run = `previewStrategy` with seed 1, no params, `bars`; per `ParamSpec` in declaration order: optIn -> tried {def, max}; min == max -> single_value; else tried {min, max} (rounded when integer), each value != def run alone and compared by `fingerprint`; any run error -> line failed with its code; seed line: seeds 2, 3, 4 with defaults, outcome by_design when `seedPolicy == SeedPolicy::Independent`; verdict: responsive if any counted line changed, else unknown if any failed, else flat
- [X] T003 Implement `strategyResponseJson` (data-model fields, `start_bar` 0) and `validateStrategyResponse` (recompute with the same registry and context, compare verdict and every line; a missing or extra line is a difference) in `src/generators/strategy_browser.cpp`

## Phase 3: User Story 1 - one strategy (P1)

**Independent test**: a test-only flat strategy is `flat`; `contour_arch` is `responsive` naming a changed setting (if it has none, use another enabled lead strategy and record its id in the test comment).

- [X] T004 [US1] Create `tests/core_standalone/strategy_response_check.cpp` with modes `flat` (copy `GeneratorRegistry::builtin()`, `add` a strategy writing a fixed 4-note phrase for any settings and seed with one setting and seed policy open, and a second with seed policy independent; both `flat`, the second's seed line `by_design`), `responsive` and `planted` (three mutated reports rejected: flat called responsive, responsive called flat, one line dropped; prints `strategy_response_check: OK planted (3 rejected)`)
- [X] T005 [US1] Register in `tests/generators/CMakeLists.txt` after the `core.strategy_browser` test (line 31): `mg_test_program(mg_core_tests strategy_response_check core_standalone/strategy_response_check.cpp)`, link mg_core; `backlog.mg_3024.ac01_flat_response_flagged` runs modes flat then responsive (PASS `strategy_response_check: OK flat responsive`), `backlog.mg_3024.ac01_planted` (PASS `strategy_response_check: OK planted [(]3 rejected[)]`), TIMEOUT 300
- [X] T006 [US1] In `src/cli/main.cpp`: add flag `response` and value `response-role` to the `preview` row of the option table (line 181); in `cmdPreview` (line 3271), before `a.positional.size() != 1`: with `--response` (one positional) print `strategyResponseJson(...).dump(1)`; refuse `--response` or `--response-role` with `--out`, `--manifest` or `--param` (exit 2, `[cli.usage]`); the existing path is untouched otherwise

## Phase 4: User Story 2 - a role (P2)

**Independent test**: `--response-role lead` lists one entry per enabled lead strategy in id order, each verdict equal to its `--response` verdict.

- [X] T007 [US2] In `src/cli/main.cpp` `cmdPreview`: `--response-role ROLE` with no positional: parse the role (unknown -> exit 5 naming the roles), `findStrategies` with that role and `includeDisabled = false`, one `strategyResponse` each, print `{schema, role, strategies[]}`; refuse a positional strategy with it (exit 2)
- [X] T008 [US2] Create `tests/cli/preview_response.cmake` and register `cli.preview_response` in `tests/cli/CMakeLists.txt` after `cli.preview_fit` (line 532) with PASS `cli.preview_response: OK`, TIMEOUT 600: `--response contour_arch` JSON fields; `--response-role lead` entries match their single reports; the refusals; `preview contour_arch --seed 1 --out a.mid` prints exactly its existing lines (the `preview ... sha256=` line, `wrote`, the `param` lines) and no response text, and its `sha256=` equals the `contour_arch` fingerprint in `tests/fixtures/catalog_baseline_118.json` when that baseline uses the same seed and bars, else the value recorded by the same command at the branch base (byte identity, FR-006); time the lead list and fail above 10 s (SC-003)

## Phase 5: Polish

- [X] T009 Add `--response` and `--response-role ROLE` to the `midigenesis preview` usage line in `docs/cli/README.md` (line 2381) and to the CLI usage text in `src/cli/main.cpp`; run the feature and regression regexes (2026-12-24, slot-6: backlog.mg_3024.ac01_*, core.strategy_browser, cli.preview_fit Passed at c93af93fd8, group-logs/g5/t2.log; cli.preview_response Passed at 38710d1201 after two fixes: a failed default run reports verdict unknown instead of stopping the role list, and the id count; BASE_SHA 6ce18427... from build-proto-c3c9a59fe9, group-logs/g5/t4.log)

## Dependencies

T001 -> T002 -> T003 -> T004/T005 and T006 -> T007 -> T008 -> T009.

## Parallel

T004/T005 (core tests) and T006 (CLI) after T003.

## Strategy and splits

MG-3024a: T001-T005 (core). MG-3024b: T006-T009 (CLI). GUI flat badge: a separate studio window split.
