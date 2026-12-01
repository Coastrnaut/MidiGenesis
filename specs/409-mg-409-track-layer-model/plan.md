# Implementation Plan: MG-409 Track layer model

**Branch**: `worktree-agent-a7a892f10ec719927` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/pianoroll/layers.h` / `src/pianoroll/layers.cpp` (mg_core, Qt-free): `TrackLayer`
(track ID, visible, editable, optional "#RRGGBB" colour) and `TrackLayerModel` (display-ordered layers, active
track ID) with typed-error operations, `reconcile` against a song snapshot, `renderOrder()` producing the MG-407
`LayerOrder`, and a versioned JSON view-preferences document (`kind: "mg.trackLayers"`, `version: 1`). The model
never touches `Composition` (no metadata, no mute/solo/lock). Tests prove byte-identical song across random
operations, rename/reorder/reopen survival (real `saveProject`/`loadProject` plus the JSON document in a temp dir),
visibility vs mute independence, refusals, and draw-list/hit-test integration.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.

**Primary Dependencies**: mg_core (`Composition`, `Json`, `Result`, `saveProject`/`loadProject` for the reopen test).

**Storage**: JSON document held by the caller; workspace `viewPreferences` table later (MG-317+). Never the song.

**Testing**: Qt-free `pianoroll_layers_check` (CTest `core.pianoroll_layers`, every preset).

**Target Platform**: Windows x64.

**Project Type**: core library extension.

**Performance Goals**: operations O(number of tracks); tracks per song are small (tens to hundreds).

**Constraints**: no score mutation, no Qt, deterministic serialization (canonical `Json::dump`).

**Scale/Scope**: up to 4,096 layers per document (typed error above, bounded parsing).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free deterministic core | Pass: mg_core only; canonical JSON. |
| IV Locks and bounded input | Pass: score locks untouched; document parsing bounded (layer count, ID range, colour format). |
| V Test-first | Pass: red-phase log; randomised operation oracle. |
| VII Privacy | Pass: document holds IDs, flags and colours only; no names, paths or user text. |
| Studio 2.0 | Pass: visibility independent of mute/solo/lock; no competing mutable score. |

Post-design re-check: pass.

## Project Structure

```text
specs/409-mg-409-track-layer-model/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/layers-contract.md
include/midigenesis/pianoroll/layers.h
src/pianoroll/layers.cpp
tests/core_standalone/pianoroll_layers_check.cpp, tests/pianoroll.cmake
docs/round3/research/track-layer-model.md
```

## Thread and transaction boundaries

The model is a value type owned by the UI (or the future workspace view-preference service); operations are
synchronous and side-effect free on the song. Persisting the document is the caller's responsibility; it is not a
score transaction and creates no revision.

## Complexity Tracking

No violations.
