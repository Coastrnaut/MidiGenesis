# Implementation Plan: MG-3000 Accents per role, local key and metre map with coverage

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3000-mg-3000-cap-evaluation-metrics-analysis-screen-eng/spec.md`

## Summary

Add a song context report to mg_core beside the playing report of MG-3056: accents per role with bar coverage, the local key of each section (or 8-bar stretch) with key coverage, and the metre map with metre coverage. `midigenesis analyze` prints it as a new `context` part; `analyze --all`, the metrics, the registry and stored songs are untouched. One core test program with planted good and wrong reports, and one CLI test.

## Technical Context

**Language/Version**: C++20 (MSVC, also GCC/Clang for Linux and macOS CI)
**Primary Dependencies**: mg_core only (analysis, core); no Qt
**Storage**: none; the report is computed on the fly and never stored
**Testing**: CTest; core standalone program in `tests/analysis/` (pattern of `playing_report_check.cpp`), one CLI test in `tests/cli/CMakeLists.txt`
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: desktop app with a Qt-free core library and CLI
**Performance Goals**: linear in the number of notes; one key estimate per stretch (as section cadences already do)
**Constraints**: offline, deterministic, no metric or registry change, `analyze --all` byte-identical
**Scale/Scope**: 1 new header, 1 new source, 2 small edits (CLI, tests CMake), 1 test file

## Constitution Check

- I Native toolchains: plain C++20 in mg_core; no new tool. PASS
- II Local-first, offline, deterministic core: the report reads the song only; no I/O, no network, no randomness. PASS
- III Modular engines: a new analysis module beside `playing_report`; no Qt in mg_core. PASS
- IV Verified MIDI correctness: bars from `TimeMap::tickToBar` and `barToTick`, metre runs from `TimeMap::meters()`, so metre changes are honoured. PASS
- V Proportionate verification: planted songs with known answers plus 4 planted wrong reports (SC-002); CLI test for the output part. PASS
- VI Honest quality claims: the accent rule and the 8-bar stretch are written in the report as conventions; no listening claim. PASS
- VII Provenance, privacy, licence: made-up test parts only; no copied music, no artist names. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3000-mg-3000-cap-evaluation-metrics-analysis-screen-eng/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/song-context.md
└── tasks.md   (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/song_context.h     NEW  structs SongContext, RoleAccents, KeyStretch, MetreRun; songContext(); songContextToJson()
src/analysis/song_context.cpp                   NEW  (globbed by src/CMakeLists.txt line 19-22, no CMake edit)
src/cli/main.cpp                                EDIT cmdAnalyze (line 956): after the `playing` part, `if (!all) out["context"] = ...`
tests/analysis/song_context_check.cpp           NEW  planted cases, one per CTest entry
tests/analysis/CMakeLists.txt                   EDIT register the program and 4 entries (pattern of lines 3-10)
tests/cli/CMakeLists.txt                        EDIT cli.analyze_context (pattern of cli.analyze, line 18 and 125)
tests/r6/end_user_paths/honesty-reasons.json    EDIT one reviewed entry for the new driver program
```

**Structure Decision**: follow MG-3056 exactly: a core report with a JSON writer, printed by `analyze` outside `--all`.

Code read for this plan:
- `src/cli/main.cpp:956-1050` cmdAnalyze: `all` flag, `playing` part added only when `!all` (line ~1033), so the same guard keeps `analyze --all` byte-identical.
- `src/analysis/section_cadence.cpp:221-263`: `localKeyOf` (anonymous namespace) cuts notes to `[barToTick(start), barToTick(start+bars))`, clears `keyDeclared`, `keyChanges`, `chords`, and calls `estimateKeyWith` with `KeyMode::NotesOnly`; unknown when `!defined || tied || !key`. 8-bar windows from bar 0 when there are no sections (lines 250-262). The new module repeats this short routine (it is not exported) so section_cadence.cpp stays untouched; the test checks the two agree on a planted song.
- `include/midigenesis/analysis/key_estimate.h:40-58`: `KeyEstimateResult{key, tied, defined, reason}`; `reason` is "empty" for no notes. `src/analysis/key_estimate.cpp:25`: drums and percussion are already left out of the key.
- `include/midigenesis/core/time.h:61-110`: `meters()` returns `MeterChange{bar, numerator, denominator}` runs; the map starts with 4/4 at bar 0 (`src/core/time.cpp:30`); `tickToBar`, `barToTick`.
- `include/midigenesis/core/score.h:46` `roleName(TrackRole)`; `Composition` fields at 122-140.
- `include/midigenesis/analysis/playing_report.h` and `tests/analysis/playing_report_check.cpp`: the model for the struct, JSON writer and test program shape (`MG_TEST_MAIN_ARGS`, one case per argument, "<prog> <case>: OK").

## Complexity Tracking

None. Proposed split outside this plan: MG-3000-gui (Quality panel words, studio window slot); the AI tools as a later follow-up (clarification 3).
