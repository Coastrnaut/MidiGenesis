# Implementation Plan: MG-3024 Strategy response (flat flag)

**Branch**: `feat/spec-ahead-10` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free function in the strategy browser runs the existing one-stage preview (`previewStrategy`, so locks, typed
errors and the note fingerprint are the ones the preview already uses) at each setting's minimum and maximum and at
seeds 2, 3 and 4, compares each run's `fingerprint` with the default run's and builds the verdict. The CLI `preview`
command gains `--response` and `--response-role ROLE`, which print `mg.strategy_response/1` JSON. Existing preview
paths are untouched.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `include/midigenesis/generators/strategy_browser.h` (`PreviewRequest`, `previewStrategy`, `findStrategies`), `include/midigenesis/generators/math.h` (`ParamSpec` min/max/def/integer/optIn line 20, `SeedPolicy` line 24, `GeneratorRegistry::add`/`enabled` lines 109-115), `src/cli/main.cpp` (`cmdPreview` line 3271, option table line 181) | **Storage**: none

**Testing**: CTest; new `tests/core_standalone/strategy_response_check.cpp` (registered in `tests/generators/CMakeLists.txt` after the `core.strategy_browser` test, line 31) with a test-only flat strategy added to a copy of the registry; new `tests/cli/preview_response.cmake` (registered in `tests/cli/CMakeLists.txt` after `cli.preview_fit`, line 532)

**Target Platform**: Windows x64 of record; Linux and macOS | **Project Type**: Qt-free core + CLI

**Performance Goals**: per strategy at most 2 x settings + 4 preview runs of 8 bars; the lead list under 10 s

**Constraints**: preview output, manifest and MIDI byte-identical without the new options; strategies unchanged; Qt-free; offline

**Scale/Scope**: about 3 h; split proposed below

## Constitution Check

II PASS (deterministic: fixed seeds, fixture context); V PASS (planted mode); VI PASS (notes compared, no quality claim); offline PASS. Post-design PASS.

## Files (opened and checked)

| File | Change |
|------|--------|
| `include/midigenesis/generators/strategy_browser.h` | `inline constexpr const char* kStrategyResponseSchema = "mg.strategy_response/1";` `struct ResponseLine {std::string name; std::vector<double> tried; std::string outcome; std::string code;};` (outcome: changed, unchanged, single_value, failed, by_design) `struct StrategyResponse {std::string strategy; int version; TrackRole role; int bars; std::string verdict; std::vector<ResponseLine> lines;};` `Result<StrategyResponse> strategyResponse(const std::string& id, const Context& ctx, int bars = 8, const GeneratorRegistry& reg = GeneratorRegistry::builtin());` `Json strategyResponseJson(const StrategyResponse&);` `Status validateStrategyResponse(const StrategyResponse&, const GeneratorRegistry&);` |
| `src/generators/strategy_browser.cpp` | the default run (seed 1, defaults); per `ParamSpec`: optIn -> tried {def, max}; else {min, max} (rounded when integer); min == max == def -> single_value; each value differing from the default compared by `fingerprint`; a failed run -> failed with its error code; seed line: seeds 2, 3, 4, outcome by_design when `seedPolicy == Independent`; verdict per FR-004; validator recomputes and compares |
| `src/cli/main.cpp` | option table line 181: flags `response`, values `response-role`; in `cmdPreview` before the positional check: `--response-role ROLE` (no positional) lists `findStrategies` with that role, enabled only, id order, one `strategyResponse` each; `--response` (one positional) prints one; refuses `--out`, `--manifest`, `--param` with either (exit 2, `cli.usage`); unknown role -> exit 5 with the role names |
| `tests/core_standalone/strategy_response_check.cpp` (new) | modes `flat` (test strategy writing the same notes for any settings and seed, and a seed-independent one), `responsive` (a built-in lead strategy, `contour_arch`, with at least one changed setting), `planted` |
| `tests/generators/CMakeLists.txt` | register `backlog.mg_3024.ac01_flat_response_flagged` (modes flat and responsive) and `backlog.mg_3024.ac01_planted` |
| `tests/cli/preview_response.cmake` (new), `tests/cli/CMakeLists.txt` | `cli.preview_response`: `--response` JSON, `--response-role lead` one line per enabled lead strategy whose verdict equals its single report, refusals, byte-identical preview output without the options |

## Tests and planted faults

- `backlog.mg_3024.ac01_flat_response_flagged`: the flat test strategy gives `flat` with every line unchanged; `contour_arch` gives `responsive` naming a changed setting.
- `backlog.mg_3024.ac01_planted`: three mutated reports (flat called responsive; responsive called flat; one setting line dropped) are each refused by `validateStrategyResponse` (PASS `strategy_response_check: OK planted [(]3 rejected[)]`).
- Regression: `^(core\.strategy_browser|cli\.strategies_|cli\.preview_fit|cli\.preview_response)$`.

## Proposed split

- MG-3024a: core function, validator and core tests (US1).
- MG-3024b: CLI options and `cli.preview_response` (US1 CLI, US2).

## Complexity Tracking

None.
