# Implementation Plan: The sound library plays pressure or says that it can't

**Branch**: `fix/midi-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The FluidSynth player gets the two pressure calls of the FluidSynth programming interface as required entry points and
sends every channel and key pressure event of a heard track at its time, on its track's channel. A library without them
is refused by the existing missing-entry-point check, which names them. The stand-in library and the in-process mock
learn the two calls. `midigenesis analyze` gets a command-line test on the guide's MPE example and a plain song.

## Technical Context

**Language/Version**: C++20, CMake presets (MSVC primary).
**Primary Dependencies**: none new. FluidSynth is loaded at run time only when the person configures it (MG-294).
**Storage**: none.
**Testing**: CTest. Core program `fluidsynth_check` (mock table), Qt test `test_fluidsynth_loader` (stand-in library
through the run-time loader), new CLI script `cli.analyze_expression`.
**Target Platform**: Windows x64 of record; Linux and macOS builds use the same code.
**Project Type**: desktop studio, command line and library.
**Performance Goals**: none (one more event kind in the render loop).
**Constraints**: mg_core stays Qt-free (src/export/fluidsynth.cpp calls only the bound table); deterministic render; no
download; tests need no real FluidSynth.
**Scale/Scope**: about 60 lines of product code, three tests.

## Constitution Check

- I Native toolchains: unchanged. Pass.
- II Local-first, offline, deterministic core: no network; the render stays deterministic (fixed order, same samples). Pass.
- III Modular engines, safe optional integrations: FluidSynth stays optional and opt-in; a library lacking the calls is
  refused with a named reason and the announced oscillator fallback (no silent switch). Pass.
- IV Verified MIDI correctness: pressure reaches the synthesiser as written. Pass.
- V Proportionate, honest verification: each AC has a test on the user's way with a planted fault; the stand-in is
  never called a real render. Pass.
- VI No unsupported claims: no listening claim on a real library. Pass.
- VII Provenance and licences: unchanged. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4125-mg-4125-pressure-heard-or-named/
├── plan.md
├── research.md
├── quickstart.md
└── tasks.md   (/speckit-tasks)
```

### Source Code (touch points)

```text
include/midigenesis/export/fluidsynth.h   FluidApi: channelPressure, keyPressure (required)
src/export/fluidsynth.cpp                 requiredFluidSymbols, bindFluidApi, missing(); render kinds 5 and 6 (line 382)
tests/core_standalone/fluid_mock.h        mock table: the two calls, counted with channel, key, value and frame
tests/core_standalone/fluidsynth_check.cpp  case: pressure reaches the mock at its frame; omitted call refused by name
tests/tools/fake_fluidsynth.cpp           stand-in: (1 + value) / 128 level per channel and per key
tests/qt/test_fluidsynth_loader.cpp       pressureIsHeard: bar levels through resolveBackend (PF-1)
tests/cli/analyze_expression.cmake        guide example and plain song through `midigenesis analyze` (PF-2)
tests/cli/CMakeLists.txt, tests/fluidsynth/CMakeLists.txt  registration
docs/mgl/README.md                        one sentence: the FluidSynth sound plays pressure
```

**Structure Decision**: existing files only, plus one CLI script.

## Complexity Tracking

None.
