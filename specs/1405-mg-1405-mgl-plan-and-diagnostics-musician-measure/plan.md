# Implementation Plan: Tempo words set a tempo in a documented range (MG-1405, AC-4)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Add a second tempo-word route. The MG-2603 route (preset band) stays for stored and recorded work; the new MG-1405
route clamps the preset value into a fixed range per word (slow 60-80, fast 130-160, upbeat 110-130) and the tempo
note names the word and its range. `midigenesis generate --prompt` (every new brief) takes the new route and, with
`--project`, stores `tempoWords: "ranges"` in the project metadata. Lead correction 2026-12-22: a lab arm request takes
the new route only when it carries `tempo_words: "ranges"`; a missing field is the MG-2603 reading. Every new lab
request is stamped at creation (the ArmRequest default), so the studio lab command (not changed) keeps P-text equal to
`generate --prompt`; a stored manifest read back with `armRequestFromManifest` keeps a missing field missing and
replays byte-identically.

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
**Scale/Scope**: about 100 lines in 7 files, one test program

## Constitution Check

- Principle I: no platform code. PASS
- Qt-free core: src/ai and src/evolution are mg_core. PASS
- Offline, no provider: the offline prompt compiler only. PASS
- Principle VII provenance: stored and recorded work keeps the earlier route (missing field = MG-2603); a stored
  request without the field replays byte-identically (MIDI and result JSON). PASS
- Goldens named: three CLI regexes (tempo_slow, tempo_fast, all_fields). PASS
- Spec Kit workflow: this folder. PASS

Re-check after design: unchanged, PASS.

## Project Structure

```text
include/midigenesis/ai/ai.h            TempoWordRoute; applyTempoWords(c, prompt, route); TempoResolution range fields
src/ai/ai.cpp                          the Ranges route and its tempo note
src/cli/main.cpp                       the three generate --prompt callers pass Ranges; --project stores tempoWords
                                       "ranges" (shared file, small change)
include/midigenesis/evolution/lab_commands.h, src/evolution/lab_commands.cpp
                                       ArmRequest::tempoWords (default "ranges" for a new request; missing = MG-2603;
                                       other values refused); generateLikeCli route parameter (no default);
                                       P-text/P-hint manifest tempo_words (only when present); armRequestFromManifest
tests/cli/studio/lab/r6_studio_lab_commands.cmake
                                       the P-text/P-hint manifests carry tempo_words "ranges" (parity kept)
tests/core_standalone/brief_tempo_words_mg1405_check.cpp, tests/core/CMakeLists.txt
tests/cli/CMakeLists.txt               cli.prompt_fields.tempo_slow, tempo_fast, all_fields regexes
```

**Structure Decision**: extend the existing MG-2603 function with a route; no new module.

## Complexity Tracking

None.
