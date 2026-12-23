# Implementation Plan: MG-1306 A private harmony track: say harmony is unknown, mark it locally, send nothing of it

**Branch**: `feat/spec-ahead-3` (spec ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free only, one part, about 2.5 h, no split. `buildScopedContext` withholds the song's chord entries in bars where
private harmony tracks sound and no shared harmony track does, and writes the fixed statement and count into
`withheld`; `scopedContextFields` shows a `harmony` row. A new local-only `localExclusionMarkers` returns marker lines
from the song and the scope; it never touches the context.

## Technical Context

**Language/Version**: C++20, mg_core (`mg::ai`), no Qt, no network, no I/O
**Testing**: `mg_core_tests shared_fields_preview_check <mode>` (tests/privacy_provider.cmake:96-99) gains two modes
**Constraints**: requests without private harmony are byte-identical; stored songs unchanged (nothing is written)

## Code facts (read 2026-12-22)

- include/midigenesis/ai/context_scope.h:40-60 `ContextScope` (privateTracks, privateRegions) and `ScopedContext`
  (withheldPrivateTracks, withheldPrivateNotes); 64-92 MG-2480 `SharedFieldRow`, `scopedContextFields`, `sharedFieldsText`.
- src/ai/consent/context_scope.cpp:99-121 skips private selected tracks (count only) and private regions (count only);
  165-178 shares every chord overlapping the window (symbol, roman, locked, estimated), regardless of private tracks;
  250-253 writes `withheld {privateTracks, privateNotes}`; 330-356 builds the rows ("chords in bars a-b", "withheld").
- Private tracks not selected are withheld from the wider summaries (line ~229).
- include/midigenesis/core/score.h:87-98 `ChordEvent` has no source track; 43-45 `TrackRole`.
- include/midigenesis/orchestration/harmony_specialist.h:29-30 `isHarmonyRole` = pad, piano, chords, strings. No file
  under src/ai includes an orchestration header today, so the scoped context keeps its own copy of the four roles and a
  test asserts it equals `isHarmonyRole` for all 13 roles.
- src/ai/bar_diff_request.cpp:104-131 builds its context through `buildScopedContext` with `privateTracks`, so it gets
  the rule for free.

## Design

1. A bar is **harmony-withheld** when at least one private harmony track (a private track, or a private region on a
   harmony track) has a note sounding in it and no shared harmony track has one. Harmony tracks: pad, piano, chords,
   strings (selected or not).
2. In `buildScopedContext`, chord entries that overlap any harmony-withheld bar are left out whole; entries lying only in
   shared-harmony or harmony-free bars stay (analysis I1). When at least one entry is left out (or a harmony-withheld bar exists in the
   window), `withheld` gains `harmony: {"bars": "<runs>", "chords": N, "statement": "Harmony of bars <runs> is not
   shared: the harmony track is private. Do not assume chords for these bars."}`; `ScopedContext::withheldChords = N`.
   With no harmony-withheld bar, the context is byte-identical to today's (the key is absent).
3. `scopedContextFields` adds a `harmony` row after `withheld` from that object: covers = the statement, count = N.
4. New `std::vector<std::string> localExclusionMarkers(const Composition&, const ContextScope&)` in context_scope.h:
   one line per private track, `Private track '<name>': not sent (<n> notes)`, in track order; a private region gives
   `Private part of '<name>', bars <a>-<b>: not sent (<n> notes)`. It reads the song directly and returns text for the
   local preview only; it never writes to a context.
5. No change to the musical summary path (FR-009).

## Constitution Check

- Qt-free core: all in mg_core `mg::ai`. PASS.
- Privacy: private names and notes never in the context; the marker only local. PASS.
- Replay: no stored field; contexts without private harmony unchanged (FR-007, SC-005). PASS.
- No provider calls in tests; no metric registry rows. PASS.

## Project Structure

```text
include/midigenesis/ai/context_scope.h   # withheldChords, localExclusionMarkers
src/ai/consent/context_scope.cpp         # rule, withheld.harmony, harmony row, markers
tests/core_standalone/shared_fields_preview_check.cpp  # modes cap0020_ac01, cap0020_ac02
tests/privacy_provider.cmake             # registrations
```

## Complexity Tracking

None.
