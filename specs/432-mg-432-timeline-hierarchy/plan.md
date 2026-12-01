# Implementation Plan: MG-432 Timeline hierarchy

**Branch**: `worktree-agent-ad5b164d6783183bb` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a new Qt-free module `timeline` (namespace `mg::tl`, `include/midigenesis/timeline/hierarchy.h`,
`src/timeline/hierarchy.cpp`, appended to `MG_CORE_MODULES`). `Timeline::build(const Composition&)` derives an
immutable read model: section entries (exact bar ticks from the song's `TimeMap`), a region partition (sections and
unsectioned gaps), per-track lanes with clips (track x region note statistics), plan status from the stored MGL plan
(`orch::wb::planState`) and the source fingerprint (SHA-256 of the canonical song JSON). The type has only const
queries; it is rebuilt after every song change. Tests compare against a brute-force oracle, prove the song is
byte-identical, prove staleness detection, and check the read-only shape at compile time plus a source scan.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX.

**Primary Dependencies**: mg_core only: `Composition`, `TimeMap`, `Result`, `sha256Hex` (core/project.h),
`orch::wb::planState` (stored plan parse), `roll::kMaxTick`/`kMaxSceneNotes` (MG-407 bounds, reused so roll and
timeline accept the same notes).

**Storage**: none. The model is never persisted (FR-006).

**Testing**: Qt-free `timeline_hierarchy_check` (CTest `core.timeline_hierarchy`, all presets incl. core-only);
Python source scan `core.timeline_readonly` (no writer/persistence includes in `src/timeline`, `include/midigenesis/timeline`).

**Target Platform**: Windows x64.

**Project Type**: core library extension.

**Performance Goals**: one pass over notes plus a binary search per note into the region list: O(N log R). 160 bars /
100,000 notes built and timed in the test (recorded, not a pass threshold; MG-436 owns navigation timing).

**Constraints**: no Qt, no network, no I/O; no mutation of the input; deterministic output.

**Scale/Scope**: up to `roll::kMaxSceneNotes` notes (typed error above), sections and tracks as in the song.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: C++20/MSVC/CMake presets. |
| II Qt-free deterministic core | Pass: module in mg_core; no Qt, network, clock or filesystem. |
| IV Verified MIDI correctness | Pass: exact integer ticks from the canonical TimeMap; oracle comparison. |
| V Test-first | Pass: red-phase log before implementation. |
| VI Honest quality | Pass: timing recorded as measured, no thresholds claimed as user-perceived performance. |
| VII Privacy | Pass: no persistence, no user text leaves the process. |
| Studio 2.0 single authority | Pass: read model only; rebuilt per snapshot; no editable copy; stale detection by fingerprint. |

Post-design re-check: pass.

## Project Structure

```text
specs/432-mg-432-timeline-hierarchy/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/hierarchy-contract.md
include/midigenesis/timeline/hierarchy.h
src/timeline/hierarchy.cpp
src/CMakeLists.txt                                (MG_CORE_MODULES += timeline)
tests/timeline.cmake                              (included from tests/CMakeLists.txt)
tests/core_standalone/timeline_hierarchy_check.cpp
tests/scripts/timeline_readonly_check.py
docs/round3/research/timeline-hierarchy.md
docs/research/sources.json, docs/research/source-register.md (S510, S511)
```

## Thread and transaction boundaries

`build` is a pure function of a const song snapshot and may run on any thread; the result is an immutable value
safe to share read-only across threads. The UI (MG-433+) rebuilds on the document's change notification. No
transaction, revision or workspace write is involved; edits started from the timeline in later features must call
the existing document/workspace edit path.

## Proof of "no duplicated editable timeline authority"

1. Compile-time: every public query returns a const reference/value; the test uses `static_assert` that
   `sections()`, `regions()`, `lanes()` return const references, and that `Timeline` has no default constructor
   path other than `build` (construction only through the factory).
2. Runtime: `toJson(song).dump()` identical before and after build and all queries (fixtures + randomized songs).
3. Staleness: after each of note edit, section move, track mute and plan text change, `isCurrentFor(edited)` is false
   and a rebuild equals the oracle for the edited song.
4. Source scan: no file under the timeline module includes workspace/persistence/project-writing headers or calls
   `saveProject`, and the module defines no `toJson`.

## Complexity Tracking

No violations.
