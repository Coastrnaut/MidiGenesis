# Implementation Plan: Bench measures input to shown frame directly

**Branch**: `feat/g-perf-bench` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3803-mg-3803-bench-input-to-frame-latency/spec.md`

## Summary

A third operator's bench beside frame_stats_bench (MG-544) and interaction_latency_bench (MG-545): it shows the real roll
window, posts mouse events to its queue and stops the clock when the window's frame was handed over (with a screen: when the
compositor has finished its next pass). The roll's paint is timed inside the same sample. A check script reads the report and
proves the relation with a known wait and with a planted report.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: Qt 6 Widgets (already linked by the studio tests), `exporter::ChunkStream` for the preview render

**Storage**: one report file, never overwritten

**Testing**: CTest `backlog.cap_0315.ac02_input_to_frame_latency`, offscreen, RUN_SERIAL

**Target Platform**: Windows x64 of record; Linux and macOS build and run it offscreen

**Project Type**: evidence program in the studio test runner

**Performance Goals**: 100 ms at p95 as a reading, never a verdict

**Constraints**: no audio device, no network, the song unchanged; the test judges no speed

**Scale/Scope**: one program, one check script, one registration

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: mg_core is untouched. PASS.
- **III Safe optional integrations**: no provider, no network. PASS.
- **IV MIDI correctness**: not touched. PASS.
- **V Proportionate, honest verification**: every sample counts, misses are printed, planted report fails. PASS.
- **VI No unsupported claims**: the report names what is not included and whether a screen was involved. PASS.
- **VII Privacy**: the report holds the processor name, system numbers and times only. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3803-mg-3803-bench-input-to-frame-latency/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/report.md
|-- checklists/requirements.md, checklists/latency.md
`-- evidence/run.md, evidence/planted.md
```

### Source Code (repository root)

```text
tests/tools/input_frame_bench.cpp        the bench
tests/perf/input_frame_check.cmake       runs it twice, reads the reports, self check with planted reports
tests/performance.cmake                  program and test registration
```

**Structure Decision**: beside the other two window benches, in the same runner and folders.
