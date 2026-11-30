# Implementation Plan: MG-215 Genre specialist

**Branch**: `worktree-agent-aa2f7586cc1d8077c` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/genre_specialist.h` and the Qt-free
`src/orchestration/genre_specialist.cpp`, following the MG-213/MG-214 pattern. It reuses:

- `gen::genreProfiles()` / `findGenreProfile` (MG-250 catalog: preset tempo range, default key, bars per chord, role
  strategies, family, metre);
- `analysis::styleTargets()`, `computeAllMetrics`, `interpretMetric` (MG-261/264/265 advisory style ranges) and
  `analysis::localizeMetric` (MG-272 bar slices) for metric targets;
- `specialist_util` (`dryRun`, `planDryRun`, `providerCommentary`) and the generator registry.

Parts:

- **`artistReference(text)`**: phrase detector used for style hints.
- **Target evaluation** (internal): core targets (tempo, meter, key mode, harmonic rhythm, roles), advisory targets
  (engine per track, metric conventions), then exceptions (intent first, then request).
- **`rankGenreProfiles(snapshot)`** and **`analyseGenre(snapshot, options, ctx)`**: selection (request, intent, best
  match), targets, exceptions, findings, optional commentary.
- **`proposeGenre(snapshot, request, ctx)`**: tempo plan revision and per-track engine transactions, each dry-run,
  confirmed and ranked; excepted and out-of-scope targets listed in `dropped`.
- **`genreProposal(snapshot, candidate)`**: MG-202 request authored by `genre_specialist`.
- **`builtinRoleProfiles()`** gains `genre_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only (MG-202 state, MG-203 role contract, MG-250 genre profiles, metric registry,
localization, MGL compiler and transactions, `specialist_util`).

**Storage**: none

**Testing**: QtTest `test_orch_genre`:

- **MGL fixture**: an original inline plan, C major, PPQ 96, 4/4, TEMPO 100, sections A and B (4 bars each), harmony
  `C | Am | F | G`, tracks LEAD (`contour_arch`), BASS (`bass_root_fifth`), DRUMS (`drums_rock`).
- **Profile-built fixture**: a song composed from a catalog profile's compose request (used for the ranking test).
- **Independent oracle** in the test: recounts tempo range, metre, key mode and role presence from the score and the
  catalog profile, and checks unchanged notes outside the candidate's track.
- Exceptions (request, intent, unused, reasonless), artist-reference refusals, locks, a scripted mock provider and a
  standalone step in `orchestration_core_check`.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: one review computes the metric vector once; at most 8 candidate dry runs

**Constraints**: deterministic; no Qt, no transport; catalog profiles only; no artist or work names

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: profile strategies through the registry; MGL transactions and plan revisions through MG-202 |
| IV MIDI correctness | Pass: tempo changes keep every note tick; compiler-validated plans |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-215/red-phase-build.log` |
| VI Honest quality | Pass: targets are conventions and advisory ranges, never quality or authenticity |
| VII Provenance | Pass: S018, S020 (register mapping for MG-215); no artist imitation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/genre_specialist.h  # new
src/orchestration/genre_specialist.cpp                # new
src/orchestration/role.cpp                            # + genre_specialist profile
src/orchestration/specialist_util.{h,cpp}             # planDryRun: a plan changing tempo/PPQ/meter compiles fresh, as MG-202 staging does (lock invariant unchanged)
tests/unit/test_orch_genre.cpp                        # new
tests/core_standalone/orchestration_check.cpp         # + genre step
docs/orchestration/genre-specialist.md                # new
docs/research/round2-musical-intelligence.md          # + MG-215 note
```

## Complexity Tracking

None.
