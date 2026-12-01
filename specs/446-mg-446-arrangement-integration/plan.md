# Implementation Plan: MG-446 Arrangement integration

**Branch**: `446-mg-446-arrangement-integration` (worktree branch `worktree-agent-a3139ac6dc0c37cfe`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

No product code. Two automated gates:

1. `core.arrangement_integration` (`tests/core_standalone/arrangement_integration_check.cpp`, Qt-free, every preset):
   large fixture (160 bars 4/4 at 120 BPM, 8 sections x 20 bars, 20 tracks, 100,000 notes, 40 chords) in a
   `MemoryWorkspaceStore`; plan (constraints via `ws::withConstraints` + `commitEnvelope(Constraints)`, energy target
   via MG-441 `setEnergyTarget`, MG-432 `tl::Timeline::build`); rearrange (MG-437 move, MG-443 intro region lock,
   MG-442 template alternative - refused while the lock blocks it, stored after the person unlocks - and an agent
   candidate via `ws::saveCandidate`); restart (all objects dropped, `WorkspaceService::open` on the same store);
   checks of tokens, history, constraints, provenance; export with `midi::compositionToSmf` + `writeSmf` + `readSmf` +
   `smfToComposition` for main and the alternative (conductor, end tick, seconds, notes); MG-444 overlay and MG-445
   comparison read without moving heads; re-locked intro refuses an agent candidate. Timings printed.
2. `test_arrangement_integration` (Qt, `tests/gui`): the same steps at studio level on an on-disk workspace with a
   48-bar fixture: `StudioDocument::attachWorkspace` + `apply` (one version per gesture), template alternative via the
   MG-442 panel, region lock via the MG-443 panel, destroy the document, attach a new one to the same directory, then
   `exporter::exportProductionMidi` into a new folder and read the written song file back.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 for the studio-level gate.

**Primary Dependencies**: MG-432..MG-445 modules; MG-322 service; MG-327 studio document attachment; MG-012 SMF; MG-15x
production export.

**Storage**: in-memory store (core) and the SQLite workspace (studio); no schema change.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: the core gate links mg_core only. |
| IV MIDI correctness | Pass: exact tick/seconds equality through write and re-read. |
| V Test-first | Pass: red-phase log (gate written before the fixes it may expose). |
| VI Honest quality | Pass: timings as measurements; no listening or usability claim. |
| VII Provenance | Pass: S624 (PROV-DM) and S085 (SMF) inform. |

Post-design re-check: pass.

## Project Structure

```text
tests/core_standalone/arrangement_integration_check.cpp, tests/arrangement.cmake
tests/gui/test_arrangement_integration.cpp
docs/round3/research/mg-446-arrangement-integration.md
```

## Complexity Tracking

No violations.
