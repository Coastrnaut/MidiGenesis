# Implementation Plan: Independent per-lane locks

**Branch**: `feat/mg-3580-3584-lane-identity` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

## Summary

The lock summary gains the IDs of locked lanes whose name does not identify them (shared or empty name), saved as `track_ids` only when present; the two lock-summary comparisons (template alternatives, document bridge) count those IDs as lock keys. A lane-level call locks or unlocks a lane by an MG-3580 reference. Locks already follow IDs in the save check (MG-829) and per-port songs copy the flag (MG-3582); tests prove both.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (core lanes, orchestration state, arrange templates, workspace bridge) | **Storage**: the song JSON already holds each lock flag; the summary JSON gains an optional key | **Testing**: section MG-3583 of `lanes_check`, written and compiled, not run | **Target Platform**: Windows, Linux, macOS | **Project Type**: library | **Performance Goals**: one pass over the tracks per summary | **Constraints**: summaries, envelopes and hashes unchanged for songs whose locked lanes have unique names | **Scale/Scope**: about 40 lines of code

## Constitution Check

Qt-free core (II/III): pass. Deterministic (song order): pass. Byte identity of existing records: the key is written only when not empty (MG-443 precedent for `regions`): pass. Tests written, run deferred: pass with note. Rechecked after design: unchanged.

## Project Structure

```text
include/midigenesis/core/lanes.h            setLaneLock(Composition&, ref, bool) -> Result<size_t>
src/core/lanes.cpp
include/midigenesis/orchestration/state.h    LockSummary::trackIds
src/orchestration/state.cpp                  lockSummaryOf fills it; lockSummaryToJson writes "track_ids" when not empty
src/arrange/templates.cpp                    lockKeys: "track:id:<n>" per listed ID
src/workspace/document_bridge.cpp            lockKeys: the same
tests/core_standalone/lanes_check.cpp        section MG-3583
```

## Design

1. `setLaneLock(c, ref, locked)`: findLane; on error return it unchanged; else set the flag and return the index.
2. `lockSummaryOf`: for each locked track in order, if its name is empty or another track has the same name, push its ID to `trackIds` (names list unchanged).
3. `lockSummaryToJson`: `locks["track_ids"]` = array of IDs, only when `trackIds` is not empty.
4. Both `lockKeys`: add `"track:id:" + std::to_string(id)` per entry of `trackIds`.

Envelope readers: the envelope stores the summary computed from the score (envelope.h: "always equal to orch::lockSummaryOf(score)"); no reader parses `locks` back into a LockSummary, so no parser change (checked with git grep for "regions" readers).

## Complexity Tracking

None.
