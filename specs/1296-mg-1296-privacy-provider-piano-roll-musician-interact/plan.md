# Implementation Plan: Whole-song zoom frame and hit check on the piano roll

**Branch**: `feat/g002-privacy` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1296-mg-1296-privacy-provider-piano-roll-musician-interact/spec.md`

## Summary

A Qt-free whole-song frame bench in the piano-roll module of mg_core. A frame renderer interface has three steps:
prepare (build the frame), draw (execute it into a toolkit-free pixel buffer) and hit (map a click to a note). The product
renderer uses the cached draw list (MG-430) and the MG-407 hit test with the inspection policy. The bench fits the whole
song into a 1,600 x 512 view, times the cold frame and the warm frames from the start of prepare to the end of draw, and
checks a fixed click sample against an independent oracle built from the rectangles drawn in that frame. A CTest check
runs the product renderer on song160, notes100k and notes1m and three plants on song160.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux/macOS)

**Primary Dependencies**: mg_core only (pianoroll scene, viewport, drawlist, render_cache, hittest, stress)

**Storage**: N/A (memory only)

**Testing**: CTest through the `mg_core_tests` multi-program executable (core_standalone check)

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: desktop application core library

**Performance Goals**: report the 33 ms software-path target (MG-544 fallback); no target asserted by CTest

**Constraints**: Qt-free, no network, no file reads; notes1m case bounded to 5 warm frames; CTest timeout 900 s

**Scale/Scope**: 7,000, 100,000 and 1,000,000 notes; up to 2,048 clicks per scene

## Constitution Check

- I Native toolchains: plain C++20 + CMake, no new dependency. PASS
- II Local-first, offline, deterministic core: Qt-free, seeded inputs, no I/O. PASS
- III Modular engines: new file in the pianoroll module, no Qt link (mg_core link guard). PASS
- V Proportionate verification: one CTest check with plants for each acceptance item. PASS
- VI Honest measurable quality: actual figures printed, target comparison labelled, no host claims. PASS
- VII Privacy: nothing sent or stored. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1296-mg-1296-privacy-provider-piano-roll-musician-interact/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/whole-song-bench.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/pianoroll/whole_song_bench.h   # interface, report, bench functions
src/pianoroll/whole_song_bench.cpp                 # pixel backend, product renderer, oracle, bench
tests/core_standalone/whole_song_bench_check.cpp   # product runs + three plants
tests/core/CMakeLists.txt                          # backlog.cap_0010.ac01..ac03 registrations
```

**Structure Decision**: one new module file in mg_core's pianoroll (globbed), one check program in mg_core_tests.

## Complexity Tracking

None.
