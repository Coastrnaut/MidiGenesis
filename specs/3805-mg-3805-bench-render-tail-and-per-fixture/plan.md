# Implementation Plan: Bench reports render tail, preemption, and edit and export latency for each fixture

**Branch**: `feat/g-perf-bench` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3805-mg-3805-bench-render-tail-and-per-fixture/spec.md`

## Summary

`studio bench run` (MG-719, MG-1814) gets two blocks, `render_latency` and `fixture_latency`, and a parameter `part` to run
one part alone. Tail comes from `audio::renderRegion`, preemption from the studio's streamed preview render
(`exporter::ChunkStream`, MG-519). Edit and export reuse the bench's own edit and its writers.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: `audio::renderRegion`, `exporter::makeSongStream` (both exist, Qt-free)

**Storage**: the bench's report, unchanged rules for `out`

**Testing**: CTest `backlog.cap_0315.ac06_render_tail_and_preemption`, `backlog.cap_0315.ac07_edit_export_latency_per_fixture`;
`cli.r6_bench_smoke` checks the whole report against its published format

**Target Platform**: Windows x64 of record; Linux and macOS

**Project Type**: studio command and its checks

**Performance Goals**: none new; the bench reports

**Constraints**: Qt-free; no sound device; existing report fields keep their form

**Scale/Scope**: one command source, one schema, two check scripts, two generated reference pages

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: no Qt; songs and seeds are the bench's own. PASS.
- **III Safe optional integrations**: no provider, no network. PASS.
- **IV MIDI correctness**: the writers are only called. PASS.
- **V Proportionate, honest verification**: all runs count; planted reports fail; no time is judged. PASS.
- **VI No unsupported claims**: the report says that the device's buffer is missing. PASS.
- **VII Privacy**: no user file, no new host data. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3805-mg-3805-bench-render-tail-and-per-fixture/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/report.md
|-- checklists/requirements.md, checklists/separate-numbers.md
`-- evidence/run.md, evidence/planted.md
```

### Source Code (repository root)

```text
src/cli/studio/studio_bench.cpp                       the two blocks, `part`, the catalog entry
resources/bench/bench-report.schema.json              the two blocks and `part`
tests/cli/bench/render_latency_check.cmake            AC-1
tests/cli/bench/fixture_latency_check.cmake           AC-2
tests/cli/CMakeLists.txt                              the two registrations
tests/resources/generated/reference/cli/              regenerated: cli-reference.md, command-catalog.md
```

**Structure Decision**: in the existing bench command, because its host record, refusals, merge and format apply unchanged.
