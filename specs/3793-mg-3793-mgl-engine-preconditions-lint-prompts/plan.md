# Implementation Plan: Engine compile preconditions in plan lint and planner prompts (MG-3793)

**Branch**: `feat/g-mgl-lint` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

AC-1: `mgl::LintOptions` gains `engineCells` (default false). When true and the plan passes the generator-free stages within
the compile limits (`previewCompile`), `lintPlan` compiles once (seed 1, engine fallback on) and turns each entry of the
compile's `familyCounts.fallbacks` (track, section, requested engine, refusal code) plus the paired
`mgl.compile.engine_fallback` diagnostic (refusal message; measured-limit hint from `gen::fallbackHint`) into an error
`lint.engine.precondition`; cells whose track and engine already have `lint.register.engine_minimum` are skipped. The rule
is appended to `rulesRun` only when it reports. CLI `mgl validate --lint` and MCP `mgl.lint` set the option; MCP keeps MG-1258's
engine-stage errors unchanged; the CLI text pairs `mgl.compile.engine_failed` with the new rule (MG-1723 pattern).

AC-2: a catalogue entry `plan.ranges` v1 (template with `{{ROLE_RANGES}}` and `{{ENGINE_MINIMUMS}}`), a function
`orch::planRangesText()` rendering it from `theory::defaultInstrumentFor(role)` (the lint's and the hard gate's default
source) and `gen::measureCatalogLimits` (cached once per process), and plan prompt version 4 (`kPlanPromptVersionRanges`):
`composedPlanSystemPrompt(4)` = plan.system v2 + `mgl::modelReferenceLintClean()` (MG-3792) + the block. `studio song create
--plan-prompt N` sets the planner's version. The earlier `PlanPromptOptions::ranges` switch, which only a test set, is gone.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX), CMake

**Primary Dependencies**: mg_core (mgl lint, compiler, preview; generators engine limits; theory instruments;
orchestration prompt kit and planner); mg_mcp; CLI

**Storage**: none

**Testing**: new `core.mgl_lint_engine_preconditions` (mg_mcp + mg_core: core option off/on, CLI-equivalent and MCP
outputs), new `ai.prompt_kit_ranges` (mg_core), new `core.studio_song_plan_prompt` (mg_studio_cli, scripted provider), regression `core.prompt_kit` (pin row added), `core.mgl_lint`,
`core.mgl_validate_engine_preconditions`, `core.songwriter_guide`, `ai.prompt_kit_lessons`, fix-it goldens
(`cli.r6_mgl_fixits*`), `unit.mcp_*` lint tests, cli/mcp suites touched

**Target Platform**: Windows x64

**Project Type**: library + CLI + MCP + prompt catalogue

**Performance Goals**: one extra compile per CLI/MCP lint; pilot plan < 10 s; limits measured once per process for the
prompt block

**Constraints**: Qt-free core; default lint unchanged (no compile); `lintRules()` unchanged; default prompts and every
existing prompt pin unchanged

**Scale/Scope**: one rule, one option, one prompt entry, one prompt version, one CLI option, three tests

## Constitution Check

- I Native toolchain: PASS. II Local-first deterministic core: the compile is local and seeded; no provider: PASS.
- III Engines unchanged; read through the registry: PASS. IV MIDI unchanged (the lint's compile result is discarded): PASS.
- V Proportionate verification with planted plans: PASS. VI No quality claim; prompt version 4 is opt-in pending a measurement:
  PASS. VII Provenance: project data only: PASS. Studio 2.0: nothing applied or stored: PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/mgl/lint.h, src/mgl/lint.cpp          # LintOptions::engineCells, rule lint.engine.precondition
src/mgl/diagnostic_registry.cpp (+ census if required)     # register the new code
src/cli/mgl_cli.cpp                                       # validate --lint sets engineCells
src/mcp/tools/mgl_tools.cpp                               # mgl.lint sets engineCells, dedupes MG-1258 errors
include/midigenesis/orchestration/prompt_kit.h, src/orchestration/prompt_kit.cpp   # plan.ranges v1, planRangesText()
include/midigenesis/orchestration/llm_song_plan.h, src/orchestration/llm_song_plan.cpp  # version 4
src/cli/studio/studio_song.cpp, docs/cli/README.md         # song create --plan-prompt N
tests/mgl/lint_engine_preconditions_check.cpp, tests/mgl/prompt_kit_ranges_check.cpp, tests/mgl/CMakeLists.txt
tests/core_standalone/prompt_kit_check.cpp                # pin row for plan.ranges v1
tests/core_standalone/songwriter_guide_check.cpp          # composed version 4 pin
tests/cli/studio/song/plan_prompt_check.cpp, tests/core/CMakeLists.txt  # core.studio_song_plan_prompt
```

## Divergence notes

- Predecessor MG-2591 (same branch) is unrecorded; files overlap only in tests/mgl/CMakeLists.txt (separate blocks).
- The new diagnostic code must be listed where the diagnostic registry/census require every lint code; checked during
  implementation by the registry tests.
