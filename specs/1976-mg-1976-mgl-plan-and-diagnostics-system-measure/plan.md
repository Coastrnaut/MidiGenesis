# Implementation Plan: engine limits in the song's own context, linted before compile (MG-1976)

**Branch**: `feat/spec-ahead-8` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The lint's engine-cell block (src/mgl/lint.cpp, `options.engineCells`, rule `lint.engine.precondition`, MG-3793) compiles
once with `engineFallback` and turns each `mgl.compile.engine_fallback` note into a finding, pairing it with
`CompileResult::familyCounts.fallbacks` (`FamilyFallback`, include/midigenesis/mgl/compiler.h). The compile is the only
place that holds the refusing cell's `gen::StrategyInput`, so the cause is computed there, behind a new opt-in compile
option, and carried in `FamilyFallback`; the lint words it.

## Technical Context

**Language/Version**: C++20 · **Primary Dependencies**: mg_core (mgl, generators) · **Storage**: none ·
**Testing**: CTest `mg_core_tests` check · **Target Platform**: Windows x64 record; Linux/macOS dev ·
**Project Type**: library + CLI + MCP · **Performance Goals**: ≤ 2 extra engine runs per refusing cell; lint on planted
plans within 2 s of the run without the cause · **Constraints**: default compile and default lint unchanged; lint JSON
gains one optional key · **Scale/Scope**: 3 files, 1 test

## Constitution Check

| Principle | Result |
|---|---|
| II Offline deterministic | pass: extra runs use the cell's own seed; same result every run |
| IV MIDI correctness | pass: extra runs are discarded; compile output unchanged (the option is off by default and only the lint turns it on) |
| V Proportionate verification | pass: one test, two planted plans, planted fault |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/mgl/compiler.h    # CompileOptions::classifyRefusals = false; FamilyFallback::cause ("section_length"|"chords"|"other"), neededBars (0 = unknown)
src/mgl/compiler.cpp                  # at the refusing cell (where `in` is built, ~line 680-720): when classifyRefusals, run the engine on a copy with in.bars = gen::kLimitProbeMaxBars; if ok -> section_length;
                                      #   else on a copy with the chords of gen::limitProbeInput(info, LimitSituation::Song) at the cell's bars; if ok -> chords; else other
src/mgl/lint.cpp                      # engineCells block: co.classifyRefusals = true; message suffix by cause; section_length uses
                                      #   gen::measureEngineLimits(reg, info, LimitSituation::Song).minBars (cached per engine in the lint call) for "needs at least N bars in a song"
src/mgl/lint.cpp lintReportJson       # "cause" key on lint.engine.precondition findings only (LintFinding gains std::string cause; empty elsewhere)
include/midigenesis/mgl/lint.h        # LintFinding::cause
tests/mgl/lint_engine_limits_context_check.cpp  # cases section_length, chords, default_unchanged, timing
tests/mgl/CMakeLists.txt              # mgl.lint_engine_limits_in_context
tests/fixtures/mgl/mg1976/            # short_section.mgl, hostile_chords.mgl, fixed_section.mgl, fixed_chords.mgl
```

## Design notes

- Fixture choice: the section-length plan uses an engine whose song-situation `minBars` is ≥ 2 (read from
  tests/resources/generated/reference/catalog/engine-limits.md at implementation; choose one with a stable refusal code);
  the chords plan uses a harmony-dependent search engine that refuses a chord set on which it fails but succeeds on the
  fixture chords (found at implementation by trying the candidates on the fixture; recorded in research.md).
- Wording: section_length → "section '<s>' is <b> bar(s); engine <e> needs at least <n> bars in a song" + hint "lengthen
  the section to <n> bars or choose another engine"; chords → "engine <e> refuses the chords of section '<s>' ([code])" +
  hint "change the section's harmony or choose an engine that follows any chords"; other → today's text.
- Both reasons (edge case): section_length is decided first, and only when the longer run succeeds AND the section's bars are below the measured song-situation minimum (FR-002); otherwise the chords run decides. Sections of 8 bars or more skip the longer run.
- `LintFinding::operator==` stays defaulted; the new field takes part in it (no external equality readers of this rule).
- Default lint, AI flow (src/orchestration/llm_song_plan.cpp `lintPlan(*check.document)`) and studio do not set
  engineCells, so nothing changes there (FR-007).

## Planted faults (for tasks)

- F1: classifyRefusals ignored (cause always "other") → cases section_length and chords fail.
- F2: the chords run uses the cell's own chords → case chords reports "other".
- F3: classifyRefusals defaults to true → case default_unchanged (compile hash of short_section.mgl with default options equals today's) fails only if output changes; also the run count check fails.

## Complexity Tracking

None.
