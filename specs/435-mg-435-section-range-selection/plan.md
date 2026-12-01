# Implementation Plan: MG-435 Section range selection

**Branch**: `worktree-agent-ad5b164d6783183bb` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `include/midigenesis/timeline/range.h` / `src/timeline/range.cpp`: `RangeScope` (exact ticks, bars, tracks,
note IDs, held-over/locked counts, section keys, fingerprint), builders `selectBars`, `selectSectionRange`,
`selectTicks`, `extendBars`, `barAtColumn`, `validateScope`, `remapScope`, `scopeText`, `scopeJson`. `SharedSelection`
gains one optional range (`setRange`, `clearRange`, `range()`), notifying only on effective change. The draw list
shows the scope band (Selection layer, translucent focus fill, Thick outline) over the marker row and scoped lanes,
plus the scope text in the header area. The view maps marker click (section, all tracks), lane canvas click (bar,
that lane's track), shift-click (extend from the anchor bar), Shift+Left/Right (extend by a bar) and Escape (clear),
emits `rangeSelected`, and exposes the scope text as status/accessible description.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the view.

**Primary Dependencies**: MG-432 Timeline (fingerprint, lanes, sections), canonical `Composition` notes, core `Json`.

**Storage**: none; the scope document is produced for consumers (edit commands, orchestration task footprints).

**Testing**: `core.timeline_range` (brute-force oracle on fixed and 200+ randomized songs, refusals, stale/remap,
document determinism, shared-selection range notifications, scope band geometry) and `test_timeline_view` additions
(click / shift-click / keyboard parity, Escape, status text, song unchanged).

**Target Platform**: Windows x64. **Project Type**: core extension + Qt widget.

**Performance Goals**: one pass over scoped tracks' notes per selection (O(N)); fingerprint once per build.

**Constraints**: no song mutation; scope document holds IDs and counts only (privacy).

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| IV Exactness | Pass: integer ticks from the canonical meter map; oracle comparison. |
| V Test-first | Pass: red-phase log. |
| VII Privacy | Pass: document has IDs/counts, no names, paths or provider data. |
| Studio 2.0 human control / locks | Pass: locked counts visible; stale scopes refused; no edits performed here. |

Post-design re-check: pass.

## Project Structure

```text
specs/435-mg-435-section-range-selection/{spec,plan,research,data-model,quickstart,tasks}.md, contracts/range-contract.md
include/midigenesis/timeline/range.h, include/midigenesis/timeline/selection.h (range), include/midigenesis/timeline/render.h (frame.range)
src/timeline/range.cpp, src/timeline/selection.cpp, src/timeline/render.cpp
src/gui/timeline_view.{h,cpp}
tests/core_standalone/timeline_range_check.cpp, tests/timeline.cmake, tests/gui/test_timeline_view.cpp
docs/round3/research/section-range-selection.md
```

## Thread and transaction boundaries

UI thread; scopes are values. Consumers must call `validateScope` against the current snapshot before acting.

## Complexity Tracking

No violations.
