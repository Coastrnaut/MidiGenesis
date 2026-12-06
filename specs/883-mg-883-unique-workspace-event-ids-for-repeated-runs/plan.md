# Implementation Plan: Unique workspace event ids for repeated runs with a pinned seed and clock

**Branch**: `feat/mg-740-886-replay-cli-fixes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: specs/883-mg-883-unique-workspace-event-ids-for-repeated-runs/spec.md; scope and acceptance from the MG-883
entry of docs/lab/engineering/autocreator.md (amendment followups1206).

## Summary

The studio host seeds one identifier generator from `--seed` (random bits) and `--clock` (timestamp bits), so a second
pinned write run on a project mints the first run's identifiers again and the store refuses it (`ws.store.constraint`,
exit 3). Fix: on a persistent project with both values pinned, count the project's stored events created at the pinned
clock (the pinned run ordinal) and, when it is not zero, derive the identifier stream's seed from the seed and the
ordinal (a Qt-free core function). A first pinned run (ordinal 0) mints exactly what it minted before.

## Technical Context

**Language/Version**: C++20, MSVC, CMake presets.
**Primary Dependencies**: mg_core workspace (ids, StoreReader::events), the studio host (src/cli/studio_core.cpp).
**Storage**: the project's workspace store (read once before the service opens it).
**Testing**: `core.ws_event_ids_per_run` (mg_core_tests program, Qt-free), `cli.r6_studio_pinned_rerun` and
`cli.r6_song_create_resume_pinned` (`cmake -P` drivers on midigenesis_ws).
**Target Platform**: Windows x64.
**Project Type**: desktop application with CLI hosts.
**Performance Goals**: one event scan per pinned project run (projects of thousands of events: well under 100 ms).
**Constraints**: Qt-free core; existing goldens byte-identical; offline.
**Scale/Scope**: two source files and one header in core, one call site in the studio host, three tests, docs note.

## Constitution Check

- Qt-free core: the derivation (`pinnedRunSeed`) and the ordinal (`pinnedRunOrdinal`) live in mg_core. PASS
- Determinism and provenance: identifiers depend only on seed, clock and stored state. PASS
- Historical fixtures preserved: ordinal 0 keeps the old stream (FR-003). PASS
- Offline default: no provider involvement. PASS
- Test-first: the three tests are written before the change and fail on the current build (rerun exits 3). PASS

## Design

1. `include/midigenesis/workspace/ids.h` / `src/workspace/ids.cpp`: `std::uint64_t pinnedRunSeed(std::uint64_t seed,
   std::uint64_t ordinal)`: returns `seed` for ordinal 0, else a SplitMix64 finalizer of `seed ^ (ordinal *
   0x9E3779B97F4A7C15)` (deterministic, different for every ordinal).
2. `include/midigenesis/workspace/store.h` / `src/workspace/store.cpp`: `Result<std::uint64_t>
   pinnedRunOrdinal(StoreReader& r, UtcTime clock)`: the number of stored events whose `createdAt.ms == clock.ms`.
3. `src/cli/studio_core.cpp`: after `host.openProject` and before `WorkspaceService::open`, when `fixed` and `seed` are
   set, read the ordinal from `access.store->read()` and reseed the shared id RNG with `pinnedRunSeed`. A read error is
   reported as the command's error (no silent fallback).
4. docs/cli/README.md: the `--clock`/`--seed` sentence gains the repeated-run rule and a change note (MG-883).

## Project Structure

```text
include/midigenesis/workspace/ids.h, store.h
src/workspace/ids.cpp, store.cpp
src/cli/studio_core.cpp
tests/core_standalone/ws_event_ids_per_run_check.cpp     # core.ws_event_ids_per_run
tests/cli/studio/pinned/pinned_rerun.cmake               # cli.r6_studio_pinned_rerun
tests/cli/studio/pinned/song_resume_pinned.cmake         # cli.r6_song_create_resume_pinned
tests/CMakeLists.txt, tests/cli/CMakeLists.txt           # registration
tests/r6/end_user_paths/honesty-reasons.json             # the two PASS_REGULAR_EXPRESSION cmake scripts
docs/cli/README.md
```

## Tests

`ctest --preset windows-msvc-release -R "^(core\.ws_event_ids_per_run|cli\.r6_studio_pinned_rerun|cli\.r6_song_create_resume_pinned)$"`

## Known issues

- Analyze U1: FR-008 (store read error) has no planted test; the CLI cannot inject a store fault. Covered by the code
  path returning the reader's error before the service opens.
- Analyze E1: dry runs persist nothing, so they cannot collide; not tested separately.

## Complexity Tracking

None.
