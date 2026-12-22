# Implementation Plan: Tempo words set a tempo in a documented range (MG-1405, AC-4)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a second tempo-word route. The MG-2603 route (preset band) stays for stored and recorded work; the new MG-1405
route clamps the preset value into a fixed range per word (slow 60-80, fast 130-160, upbeat 110-130) and the tempo
note names the word and its range. `midigenesis generate --prompt` (every new brief) takes the new route; the lab arm
takes it too unless its request has `tempo_words: "earlier"` (MG-2603 parity of P-text and generate).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (src/ai prompt compiler, gen presets), src/evolution lab commands, CLI
**Storage**: N/A (stored requests already carry the numeric tempo)
**Testing**: CTest; new core program `brief_tempo_words_mg1405_check` registered as `core.brief.tempo_words`; the CLI
`cli.prompt_fields.*` tests re-run (three regexes updated)
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same core)
**Project Type**: library + CLI
**Performance Goals**: none (one clamp)
**Constraints**: Qt-free core, offline, deterministic; stored requests and recorded lab prompts unchanged
**Scale/Scope**: about 60 lines in 5 files, one test program

## Constitution Check

- Principle I: no platform code. PASS
- Qt-free core: src/ai and src/evolution are mg_core. PASS
- Offline, no provider: the offline prompt compiler only. PASS
- Principle VII provenance: stored and recorded work keeps the earlier route (missing field = MG-2603). PASS
- Goldens named: three CLI regexes (tempo_slow, tempo_fast, all_fields). PASS
- Spec Kit workflow: this folder. PASS

Re-check after design: unchanged, PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h            TempoWordRoute; applyTempoWords(c, prompt, route); TempoResolution range fields
src/ai/ai.cpp                          the Ranges route and its tempo note
src/cli/main.cpp                       the three generate --prompt callers pass Ranges (shared file, small change)
include/midigenesis/evolution/lab_commands.h, src/evolution/lab_commands.cpp
                                       ArmRequest::tempoWords ("earlier" or missing); generateLikeCli route parameter
tests/core_standalone/brief_tempo_words_mg1405_check.cpp, tests/core/CMakeLists.txt
tests/cli/CMakeLists.txt               cli.prompt_fields.tempo_slow, tempo_fast, all_fields regexes
```

**Structure Decision**: extend the existing MG-2603 function with a route; no new module.

## Complexity Tracking

None.
