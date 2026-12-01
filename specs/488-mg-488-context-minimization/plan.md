# Implementation Plan: MG-488 Context minimization

**Branch**: worktree branch (spec dir `488-mg-488-context-minimization`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The predecessor MG-487 is done in this branch. MG-485 is deferred (it needs workspace persistence), and this feature does not use anything from it.

## Summary

Two Qt-free additions in mg_core (`include/midigenesis/ai/context_scope.h`, `src/ai/context_scope.cpp`):

1. `buildScopedContext(composition, scope, privacyPolicy)` produces a deterministic compact JSON context. It holds the global musical facts, the selected tracks' notes in the selected bars, the overlapping chords and sections, the locks as constraints, the redacted and capped user constraints, the counts, and, only when opted in, the wider-context summaries. Private tracks and regions are excluded before anything else. Metadata is never read. The title and track names follow the existing `PrivacyPolicy` toggles.
2. `rawMediaViolation(request)` detects raw media or file content. The existing `PrivacyFilteredProvider` (the privacy layer of every MG-482 chain) refuses such requests with `privacy.raw_media` (PolicyRefused) before the inner provider sees them, unless `PrivacyPolicy::allowRawMedia` is set (default false).

The payload inspector (MG-487) needs no change: a scoped context is request text, so the inspector shows it.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; mg_core only (no Qt, no I/O)
**Testing**: `tests/unit/test_context_minimization.cpp` (fixture song of 3 tracks × 32 bars with locks, private marks, metadata, title and names), and raw-media fixtures through a factory chain with a counting mock adapter in `tests/qt/test_context_chain.cpp`. The Qt-free smoke is extended in `tests/core_standalone/provider_routing_check.cpp`.
**Constraints**: deterministic (SC-004); bounded (note cap 1..20000, default 2000; constraint texts at most 16, each at most 400 characters)

## Constitution Check

- II (local-first, deterministic core): pure, deterministic, core-only. Pass.
- VII (privacy): minimization, private exclusion, no metadata, raw-media refusal. Pass.
- V (test-first): red-phase log. Planned.

## Design

```cpp
namespace mg::ai {
struct PrivateRegion { StableId track = 0; int startBar = 0; int bars = 0; };  // bars 0 = to end
struct ContextScope {
    std::vector<StableId> tracks;           // selected (required)
    int startBar = 0, bars = 0;             // 0-based; bars 0 = to the end of the song
    std::vector<std::string> constraints;   // user constraints (redacted, <= 16 x 400 chars)
    bool widerContext = false;              // opt-in summaries
    std::vector<StableId> privateTracks;
    std::vector<PrivateRegion> privateRegions;
    std::size_t maxNotes = 2000;            // 1..20000
};
struct ScopedContext {
    Json context; std::string text;          // compact JSON
    int sharedTracks = 0, sharedNotes = 0, lockedNotes = 0;
    int withheldPrivateTracks = 0, withheldPrivateNotes = 0;
    bool truncated = false; bool wider = false;
    RedactionReport report;
};
Result<ScopedContext> buildScopedContext(const Composition&, const ContextScope&, const PrivacyPolicy&);
// codes: context.empty_selection, context.unknown_track, context.bad_range, context.bad_limits
std::optional<std::string> rawMediaViolation(const StructuredRequest& req);  // kind: data_uri|file_uri|base64|signature|binary
}
// PrivacyPolicy::allowRawMedia (default false); PrivacyFilteredProvider refuses privacy.raw_media.
```

The song length in bars comes from the last note end, chord end or section end (at least 1 bar). Notes are kept when `startBar <= bar(note.start) < endBar`. Sorting is by start, then pitch, then id.

JSON layout (keys in fixed order via the project Json object, which keeps sorted keys): `scope {startBar, bars, wider}`, `music {tempo, meter, key}`, `title` (only when shared), `tracks [{ref, role, locked, notes [[bar, offset, duration, pitch, velocity, locked]]}]`, `chords [{bar, symbol, roman, locked}]`, `sections [{label, type, startBar, bars, locked}]`, `constraints {lockedTracks, lockedSections, lockedNotes, lockedChords, user [...]}`, `withheld {privateTracks, privateNotes}`, and, when wider: `song {sections [...], otherTracks [{ref, role, notes, low, high}]}`.

## Project Structure

```text
include/midigenesis/ai/context_scope.h (new), src/ai/context_scope.cpp (new)
include/midigenesis/ai/privacy.h, src/ai/privacy.cpp (allowRawMedia + guard in PrivacyFilteredProvider)
tests/unit/test_context_minimization.cpp (new), tests/qt/test_context_chain.cpp (new)
tests/core_standalone/provider_routing_check.cpp (smoke)
docs/guides/provider-operations.md, docs/round3/research/mg-488-context-minimization.md, docs/research/*
```

## Complexity Tracking

None.
