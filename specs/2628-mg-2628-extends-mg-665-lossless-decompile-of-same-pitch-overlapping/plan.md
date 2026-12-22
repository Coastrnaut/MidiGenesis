# Implementation Plan: Lossless decompile of a pickup and of overflow lanes through MIDI (MG-2628)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2628-mg-2628-extends-mg-665-lossless-decompile-of-same-pitch-overlapping/spec.md`

## Summary

`mgl decompile` reads a pickup-shaped score (FR-001) back as `PICKUP <length>` with plan bar = score bar, sections tiled
from bar 1 and patches from bar 0. Every other score keeps its exact old output. The MG-665 overlap check gains a MIDI
route step and a pickup step; a new CLI test `backlog.r8_355.ac02` proves the CLI output.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (src/mgl decompiler and timeline, src/midi SMF writer/reader)

**Storage**: N/A (plan text, .mgproj and .mid fixtures written to the test work folder)

**Testing**: CTest: `mgl.r6_decompile_overlap_lossless` (core check program, extended), new `backlog.r8_355.ac02`
(cmake -P script driving `midigenesis mgl compile/decompile`), regressions `mgl.decompile`, `cli.mgl_decompile_overlap`,
`cli.mgl_import`, `cli.mgl_plan_level_roundtrip`, `cli.mgl_lint_summary_mg1723`

**Target Platform**: Windows x64 of record; Linux and macOS dev platforms

**Project Type**: library + CLI

**Performance Goals**: one extra timeline build per pickup-shaped score; negligible

**Constraints**: Qt-free core, offline, deterministic; no new diagnostic code, option, exit code or MGL construct

**Scale/Scope**: one source file (src/mgl/decompiler.cpp), one header field (DecompileOptions::readPickup, test seam,
default true), two tests

## Constitution Check

- I Native toolchains: C++/CMake only, no new language. PASS
- II Local-first, offline, deterministic core: change in mg_core, no Qt, no network, same input same plan. PASS
- IV Verified MIDI correctness: roundtrip of note events, meters and tempos proven on planted fixtures and the MG-665
  overlap fixture, including the MIDI route. PASS
- V Proportionate verification: feature tests plus the existing decompile suites; planted faults for both ACs. PASS
- VI No unsupported claims: AC-3..AC-5 named as covered by existing tests, not re-claimed. PASS
- VII Provenance and licence: planted fixtures written by this feature, no copied music. PASS

Post-design re-check: PASS (no change).

## Project Structure

### Documentation (this feature)

```text
specs/2628-mg-2628-extends-mg-665-lossless-decompile-of-same-pitch-overlapping/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/decompile-pickup.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/decompiler.h   DecompileOptions::readPickup (default true; false = MG-665 behaviour, planted fault)
src/mgl/decompiler.cpp                 pickup detection and bar mapping
tests/core_standalone/mgl_r6_decompile_overlap_check.cpp   MIDI-route lanes step, pickup step, planted faults
tests/cli/mgl_decompile_pickup_mg2628.cmake                  backlog.r8_355.ac02
tests/cli/CMakeLists.txt (or the file that registers cli.mgl_decompile_overlap)   registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv  row if the core filter drops the new CLI test
```

**Structure Decision**: single project; edits stay in src/mgl and its tests (slot 5 owns the export roundtrip report).

## Design

1. After the meters are read, decide `pickup` (FR-001): `readPickup` and meters()[0].bar == 0 and meters()[1].bar == 1
   and ticks of bar 0 < ticks of bar 1 and totalBars >= 2 and no section with startBar 0 and no chord overlapping
   [0, barToTick(1)). Then build a probe Document holding `PICKUP encodeDuration(bar0)` and the meters from index 1 (bar
   number = score bar; the score bar 1 meter carries no AT BAR), build its timeline and require
   `timeMap().meters()` == the score's meters (bar, numerator, denominator). Any failure: old path.
2. In pickup mode: `d.pickup` set; meters as in the probe; section tiling starts at score bar 1 (filler `GAP_n` from 1,
   `ALL` from 1 with totalBars-1 bars, `TAIL` unchanged); patches (tracks and overflow lanes) BARS 0..totalBars-1.
3. Tempos, notes, controls already go through the plan timeline (tickToPosition), which maps ticks in bar 0 to BAR 0.
4. Non-pickup path untouched, so byte-identity (FR-004) holds by construction; proven by the existing suites.

## Complexity Tracking

None.
