# Implementation Plan: MG-3327 Preview outcomes: identical, changed, unavailable, silent

**Branch**: `feat/spec-ahead-9` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free classifier in the orchestration module labels a list of loaded previews: `reference`, `identical`, `changed`,
`silent` or `unavailable`. It compares exact note keys only. A new `studio preview outcomes` row loads each input: an MGL plan
through `orch::wb::loadPlan` at the seed, or a MIDI file through `openSongFile`. It turns load failures into `unavailable`,
and reads the compiler's `mgl.compile.engine_fallback` warnings to list the declared and played engine per track.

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
   - `struct PreviewInput { std::string name; std::string kind; std::optional<Composition> song; std::optional<Error>
     refusal; std::vector<EngineRow> engines; }`, with `EngineRow {track, declared, played}`;
   - `Result<OutcomeReport> labelPreviews(const std::vector<PreviewInput>&, std::uint64_t seed)`;
   - the note key is (track index, start x L / ppq, duration x L / ppq, pitch, velocity, channel), where L is the least common
     multiple of all available inputs' ppq. The keys are sorted;
   - metadata: track names, title, text and markers, and the key signature. The time signature is metadata too (spec FR-003).
     Other sounding layers: programs, controllers and the tempo map;
   - labels: `unavailable` when there is a refusal; `silent` when there are 0 notes; the reference is the first remaining
     preview; then `identical` or `changed` by key list equality. `group` numbers distinct key lists in input order;
   - summary: counts per label, distinct_outputs, and insufficient (fewer than 2 available previews).
2. `src/cli/studio/studio_preview_outcomes.cpp`: `addPreviewOutcomesCommand(r)`, declared in studio_core.h and called from
   `addBuiltinCommands`:
   - `.mgl` or `.json` plan: read the text, then `loadPlan(text, seed)`. On failure, the refusal is `planPathRefusal(r)`.
     Engines: each track's `engine` is the declared engine, and each `mgl.compile.engine_fallback` warning gives the played
     engine for that track (several sections are listed once each);
   - `.mid` or `.midi`: `openSongFile`. An error is the refusal;
   - any other extension, fewer than 2 or more than 32 inputs: exit 2 (`studio.usage.input`).
   - The command writes no file, takes no workspace, and exits 0 whatever the labels are.
3. The generated command catalog and interface index are regenerated.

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
