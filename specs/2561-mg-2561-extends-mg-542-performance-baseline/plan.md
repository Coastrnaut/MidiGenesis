# Implementation Plan: Memory growth over many edits and a withheld claim on a loaded host

**Branch**: `feat/g-originality-perf` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2561-mg-2561-extends-mg-542-performance-baseline/spec.md`

## Summary

The MG-542 tool `studio_baseline` (tests/tools/studio_baseline.cpp, run through `mg_studio_tests`) writes schema
`mg.studio.baseline.v2`: a seventh journey `edit_growth` (child process, as the others) applies N durable velocity
edits through `StudioDocument::apply` + `flushAutosave` and samples `platform::processMemory()` (`workingSet`,
`privateBytes`) at 0, S, 2S, ... N edits; and a top-level `claim` {status, reason} derived from `loaded_host`. Options
`--growth-edits N --growth-step S` (defaults 120/20). The checker `mg_repo_check perf-baseline`
(tools/repo_check/checks/perf_baseline.cpp) keeps v1 rules for v1 reports and adds the v2 rules (growth record
consistency, claim present and consistent, `--baseline` refuses a withheld claim). Tests: `backlog.r8_288.ac01` runs the
tool with only `edit_growth` at a small count and asserts the record's structure, then runs the checker on planted v2
fixtures (valid, growth missing, growth inconsistent); `backlog.r8_288.ac02` runs the checker on planted claim fixtures.
The existing smoke passes small growth counts so it stays short.

## Technical Context

**Language/Version**: C++20; CMake script tests (3.25 policy line)

**Primary Dependencies**: Qt 6 Widgets in the test tool (unchanged); mg_platform memory seam; mg_repo_check (Qt-free)

**Storage**: report JSON files in the build tree; planted fixtures under tests/fixtures/perf/

**Testing**: CTest: `backlog.r8_288.ac01`, `backlog.r8_288.ac02`, existing `perf.studio_baseline_smoke`, `perf.studio_baseline_checker`, `perf.studio_baseline_record`

**Target Platform**: Windows x64 record; Linux/macOS development (memory seam exists on all three)

**Project Type**: test/evidence tool plus repository checker

**Performance Goals**: ac01 under 60 s (growth 6 edits, step 2; one child process)

**Constraints**: v1 behaviour and the r6-276 parity record unchanged; no timing assertions; offscreen Qt with timeout

**Scale/Scope**: 2 source files, 1 smoke script edit, 1 new test script, 6 planted fixtures, 2 test registrations

## Constitution Check

- **I Native toolchains**: C++/CMake only. PASS.
- **II Offline, deterministic core**: no core change; offline tool. PASS.
- **III Integrations**: none. PASS.
- **IV MIDI correctness**: edits are checked by the output hash. PASS.
- **V Proportionate verification**: planted fixtures for every checker rule, a bounded real run for the record. PASS.
- **VI Honest quality, no unsupported claims**: the withheld claim is exactly this principle applied to loaded hosts. PASS.
- **VII Provenance/licence**: synthetic stress song; no personal paths (the existing personal-path rule applies). PASS.

Post-design re-check: PASS.

## Project Structure

```text
tests/tools/studio_baseline.cpp                 # v2 schema, edit_growth journey, claim, growth options
tools/repo_check/checks/perf_baseline.cpp       # v2 rules
tests/perf/studio_baseline_smoke.cmake          # small growth counts
tests/perf/edit_growth_check.cmake              # new: ac01 / ac02 driver
tests/fixtures/perf/baseline_v2_*.json          # planted v2 reports
tests/performance.cmake                         # registrations
```

**Structure Decision**: extend the existing tool and checker; no new program.

## Complexity Tracking

None.
