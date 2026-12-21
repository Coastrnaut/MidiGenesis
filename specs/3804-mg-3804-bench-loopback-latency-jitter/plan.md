# Implementation Plan: Bench reports round-trip loopback latency, jitter and the device path

**Branch**: `feat/g-perf-bench` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3804-mg-3804-bench-loopback-latency-jitter/spec.md`

## Summary

An operator's bench beside the other latency benches. It uses the studio's own MIDI output and input services (MG-521,
MG-523) and the test notes of the loopback check (MG-2554), sends one note at a time and times it with the steady clock. A
stand-in puts known delays on a clock of its own behind the existing mock ports, so the arithmetic is tested exactly.

## Technical Context

**Language/Version**: C++20, CMake

**Primary Dependencies**: `qt::MidiInputService`, `qt::MidiOutputService`, `midi::loopback` (all exist)

**Storage**: one report file, never overwritten

**Testing**: CTest `backlog.cap_0315.ac04_loopback_latency_jitter`

**Target Platform**: Windows x64 for a measurement; elsewhere there is no MIDI port, so the report says not measured

**Project Type**: evidence program in the studio test runner

**Performance Goals**: none; the bench reports

**Constraints**: a device is opened only by name; no note stays sounding; no network

**Scale/Scope**: one program, one check script, one registration

## Constitution Check

- **I Native toolchains**: C++ and CMake only. PASS.
- **II Local-first, deterministic core**: mg_core is untouched. PASS.
- **III Safe optional integrations**: no provider, no network; no device without its name. PASS.
- **IV MIDI correctness**: every note-on has its note-off and the run ends with the safe reset. PASS.
- **V Proportionate, honest verification**: stand-in figures are exact and never called a measurement. PASS.
- **VI No unsupported claims**: no real-device figure is claimed by this feature. PASS.
- **VII Privacy**: the report holds the two device names the operator typed, nothing else about the machine. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3804-mg-3804-bench-loopback-latency-jitter/
|-- spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
|-- contracts/report.md
|-- checklists/requirements.md, checklists/loopback.md
`-- evidence/run.md, evidence/planted.md
```

### Source Code (repository root)

```text
tests/tools/loopback_latency_bench.cpp     the bench
tests/perf/loopback_latency_check.cmake    runs it four times, reads the reports, planted reports
tests/performance.cmake                    program and test registration
```

**Structure Decision**: beside the other operator's benches, in the same runner and folders.
