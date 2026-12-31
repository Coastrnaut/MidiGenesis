# Implementation Plan: MG-3327 Preview outcomes: identical, changed, unavailable, silent

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free classifier in the orchestration module labels a list of loaded previews: `reference`, `identical`, `changed`,
`silent` or `unavailable`. It compares exact note keys only. A new `studio preview outcomes` row loads each input: an MGL plan
through `orch::wb::loadPlan` at the seed, or a MIDI file through `openSongFile`. It turns load failures into `unavailable`,
and lists the declared engine per track with the compiler's engine swaps (`LoadResult::engineSwaps`, MG-4274).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev)
**Primary Dependencies**: mg_core (orchestration, mgl, midi)
**Storage**: none (reads its inputs, writes nothing)
**Testing**: CTest: a core_standalone check program plus a CLI cmake script
**Target Platform**: Windows x64 (record), Linux and macOS (dev)
**Project Type**: library module plus a CLI row
**Performance Goals**: 32 inputs in under 10 s
**Constraints**: offline, deterministic, Qt-free core, no metric or registry row (decision 325), no writes
**Scale/Scope**: 2 to 32 inputs

## Code read for this plan

- `include/midigenesis/orchestration/workbench.h:52-69`: `LoadResult {composition, diagnostics}`,
  `loadPlan(text, seed, current = nullptr)` (never modifies `current`), and `planPathRefusal(r)`, which gives
  ws.service.locked or ws.plan.invalid.
- `src/mgl/compiler.cpp:729-760`: with `engineFallback` (default true, include/midigenesis/mgl/compiler.h:46) a failing
  engine is replaced per section. The compiler adds a Warning diagnostic `mgl.compile.engine_fallback`
  (`describeFallback(fallback, track, section)`), and the track's notes then come from `fallback->used`. An empty `used`
  means the section is left silent.
- `include/midigenesis/generators/engine_limits.h:54-66`: EngineFallback {requested, used, code, message, attempts, stage}.
- `tests/core_standalone/fallback_stage_check.cpp:91-100`: a plan whose lead engine `ra_reversible_palindrome` refuses a
  one-bar intro gives exactly one `mgl.compile.engine_fallback` warning. This is the fixture for US1 scenario 6.
- `include/midigenesis/midi/song_open.h:45-51`: `openSongFile(path, options)` gives the song or an io.* or smf.* error.
- `include/midigenesis/core/score.h:19-27` (Note: start, duration, pitch, velocity) and 52-68 (Track: name, role, channel,
  program, engine, notes, controls). `core/time.h:61-64`: `TimeMap::ppq()`.
- `src/cli/studio/studio_commands.cpp:208-275`: `addBuiltinCommands`, where `addSmfRisksCommand(r)` (MG-3334) shows the
  pattern for a new row.

## Design

1. `include/midigenesis/orchestration/preview_outcomes.h` and `src/orchestration/preview_outcomes.cpp`:
   - `PreviewInput` and `EngineRow {track, declared, swaps}` as in data-model.md;
   - `OutcomeReport labelPreviews(const std::vector<PreviewInput>&, std::uint64_t seed)`; it cannot fail;
   - the note key is (channel, start, length, pitch, velocity) with `Rational` quarter notes, sorted; muted tracks and notes of
     velocity 0 left out;
   - what else is heard: the tempo map without repeats; per channel with a heard note the program in force and the controllers;
     the system exclusive messages of a file;
   - metadata: track names, title, sections, texts and markers, the key and the time signature (spec FR-003);
   - labels: `unavailable` when there is a refusal; `silent` when there is no heard note; the reference is the first remaining
     preview; then `identical` or `changed` by equality of everything heard. `group` numbers distinct outputs in input order;
   - summary: counts per label, distinct_outputs, and insufficient (fewer than 2 previews neither unavailable nor silent).
2. `src/cli/studio/studio_preview_outcomes.cpp`: `addPreviewOutcomesCommand(r)`, declared in studio_core.h and called from
   `addBuiltinCommands`:
   - `.mgl` or `.json` plan: read the text, then `loadPlan(text, seed)`. On failure, the refusal is `planPathRefusal(r)`.
     Engines: each track's `engine` is the declared engine, and `engineSwaps` gives the bars another engine played or that are
     silent;
   - `.mid` or `.midi`: `readMidiFile`, `openSong`, and `doc::read` for texts and system exclusive. An error is the refusal;
   - `--input` repeats: its schema type is `array`, and studio_core.cpp passes every value on for such a command;
   - any other extension, fewer than 2 or more than 32 inputs: exit 2 (`studio.usage.input`).
   - The command writes no file, takes no workspace, and exits 0 whatever the labels are.
3. The generated command catalog, CLI reference and interface index are regenerated; tests/cli/studio/parity/parity-map.json and
   docs/cli/README.md get one row by hand.

## Constitution Check

- Qt-free core: the classifier is in orchestration (mg_core). PASS.
- Offline, no provider, no spend. PASS.
- Stored projects replay unchanged: plans are compiled with `current = nullptr` in memory, and no project is opened. PASS.
- No metric registry rows (decision 325): labels come from note keys only. PASS.
- No silent fallback: an engine fallback is shown per track, and a refused preview is `unavailable` with its code. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/preview_outcomes.h    (new)
src/orchestration/preview_outcomes.cpp                  (new)
src/cli/studio/studio_preview_outcomes.cpp              (new)
src/cli/studio/studio_core.h, studio_commands.cpp       (one declaration, one call)
tests/core_standalone/preview_outcomes_check.cpp        (new)
tests/core/CMakeLists.txt                               (one mg_test_program block)
tests/cli/studio/preview/preview_outcomes_cli.cmake     (new) + fixtures/
tests/cli/CMakeLists.txt                                (one add_test block)
tests/resources/generated/reference/cli/command-catalog.md, interface-index.json (regenerated)
```

## Complexity Tracking

None. About 3 h. GUI split MG-3327b.
