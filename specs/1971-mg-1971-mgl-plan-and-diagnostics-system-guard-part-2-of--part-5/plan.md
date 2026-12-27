# Implementation Plan: whole-number parameters refused on every path (MG-1971)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The refusal already exists in three places that share one rule: `gen::checkParamValue` / `gen::checkStrategyParam`
(src/generators/engines/math_engines.cpp; codes `registry.param_integer` and `params.integer`), the MGL plan check
`Validator::paramValue` (src/mgl/semantic.cpp, `mgl.sem.param_integer` / `mgl.sem.param_truncated`) and the section
override check (src/mgl/arrangement.cpp line ~325, `mgl.sem.param_integer`). This feature adds (1) one end-to-end test
over the five paths and (2) a catalogue audit that finds parameters an engine rounds down without a catalogue mark, and
marks each finding in its engine's `ParamSpec` (include/midigenesis/generators/math.h: `integer`, `truncated`).

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (generators, mgl), mg_mcp for the MCP path ·
**Storage**: none · **Testing**: CTest `mg_core_tests` check program · **Target Platform**: Windows x64 record, Linux/macOS dev ·
**Project Type**: library + CLI · **Performance Goals**: audit within 300 s · **Constraints**: no change of compile output
for any corpus document; offline · **Scale/Scope**: 1 check program, an allow-list file, catalogue marks for any finding

## Constitution Check

| Principle | Result |
|---|---|
| II Offline deterministic core | pass: audit runs engines on `gen::catalogFixtureInput` (math.h) in-process |
| IV MIDI correctness | pass: only `truncated` marks are added to existing parameters unless the corpus has no fractional use |
| V Proportionate verification | pass: one test, planted engine fault |
| VI Honest quality | pass: the audit names suspects; the allow-list carries reasons |

Post-design re-check: pass.

## Project Structure

```text
tests/mgl/integer_param_fraction_check.cpp       # new: cases paths, audit
tests/mgl/integer_param_fraction_allow.txt       # new: reviewed allow-list (engine<TAB>param<TAB>reason), sorted
tests/mgl/CMakeLists.txt                         # mgl.integer_param_fraction (paths) and mgl.integer_param_fraction_audit
tests/fixtures/mgl/mg1971/                       # planted plans: track_param.mgl, override_param.mgl, json_param.json, truncated_param.mgl
src/generators/engines/*.cpp                     # only the ParamSpec marks of engines the audit finds (truncated = true)
```

**Structure Decision**: no product code path changes unless the audit finds unmarked rounding; then only `ParamSpec`
flags change, and the catalogue docs regenerate (tests/resources/generated/reference/catalog/*, through the existing
generated-reference update) because the catalogue metadata prints `integer` and `truncated`.

## Design notes

- Paths case: (a) `mgl::checkPlan` on track_param.mgl and override_param.mgl and json_param.json → `mgl.sem.param_integer`
  naming the parameter and "use 2 or 3"; (b) `gen::checkStrategyParam(info, "steps", 2.7)` → `params.integer` (the
  function the CLI `generate --param` (src/cli/param_parse.cpp) and the MCP generator tools (src/mcp/tools/generator_tools.cpp)
  call); (c) the CLI path once through `midigenesis generate` in a CLI test is not added: the shared function is
  the contract, and the existing CLI and MCP tests of `params.integer` stay; (d) truncated_param.mgl → warning
  `mgl.sem.param_truncated` and compile ok.
- Engine and parameter for the planted cases: the first built-in engine that has an `integer` parameter, chosen at run
  time from `GeneratorRegistry::builtin()`, so the test does not pin an engine id.
- Audit case: for each enabled built-in strategy, for each `ParamSpec` with `!integer && !truncated` and `max - min >= 1`:
  pick k1 = ceil(min), k2 = floor((min+max)/2), k3 = floor(max) - 1 (clamped to [min, max-0.5]); run the strategy
  on `catalogFixtureInput(info)` with the parameter at k and k+0.5 (other params default, opt-in params switched on);
  identical notes on all three pairs → suspect. Fail on suspects not in the allow-list; print each as
  "suspect <engine> <param>". Planted fault: a local `GeneratorRegistry` with a test strategy (`GeneratorRegistry::add`)
  that floors an unmarked parameter must be reported.
- Each real suspect found during implementation: add `truncated = true` to its ParamSpec (warning only, old plans compile
  the same), or, when the corpus and MGL fixtures never give it a fraction, `integer = true`; or allow-list with a reason.

## Planted faults (for tasks)

- F1: `paramValue` skips the integer check for section overrides → override_param.mgl passes.
- F2: the audit probes only k1 → a strategy that floors only above the midpoint is missed.
- F3: the test strategy floors silently and is not reported → audit case fails.

## Complexity Tracking

None.
