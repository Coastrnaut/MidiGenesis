# Implementation Plan: MG-531 Accessible arrangement

**Branch**: worktree branch (spec dir `531-mg-531-accessible-arrangement`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: MG-530 (piano-roll accessibility) is built concurrently by another agent in `src/pianoroll`
and `src/gui/pianoroll*`; this feature does not edit those files. Builds on MG-433..MG-436 (timeline view), MG-444
(agent overlay), MG-527..MG-529.

## Summary

1. **Qt-free wording and parity table** (mg_core, module `arrange`): new `include/midigenesis/arrange/accessible_arrangement.h`
   and `src/arrange/accessible_arrangement.cpp`:
   - `struct KeyEquivalent { std::string id, pointer, keys, endState; }` and `const std::vector<KeyEquivalent>& timelineKeyEquivalents()`
     (marker click, lane header click, Ctrl+click, bar click, Shift+click, overview click, wheel, Ctrl+wheel, tooltip, Esc).
   - `std::string cellStatusText(const Composition& song, const tl::Timeline& tl, StableId track, std::size_t section, const AgentOverlay* overlay)`:
     "<track> (track i of n), <section label> bars a-b: <work>" where work is `overlay->cellText(cell)` plus stale ids,
     "no AI work recorded here", or "AI work is shown for a song workspace only" (overlay null). `section == tl::kNoSection`
     summarises the track's cells.
   - `std::string arrangementListing(const Composition&, const tl::Timeline&, const AgentOverlay*)`: per track, per
     section: note count (from the timeline clips) and work; then items without a cell.
   - `int keyboardStartBar(const tl::Timeline&, std::optional<std::size_t> section, int firstVisibleBar)`: the clarified start rule, clamped.
2. **Timeline view keys** (`src/gui/timeline_view.h/.cpp`):
   - Enter/Space: selects the focused section's range (all tracks), as a marker click.
   - Ctrl+Up/Down: `selectLane(next, true)`, as Ctrl+click on a lane header.
   - Ctrl+Left/Right: bar cursor on the active lane's scope tracks (`selectBars(bar, bar+1)`), as a bar click (selects lane 0 first when none is active, as the click selects its lane).
   - Shift+Left/Right: starts the anchor at the cursor (or the start bar) when none exists, and clamps to the last bar.
   - Ctrl+L: listing mode (statusText = listing until the next key or click).
   - `setAgentOverlay(const arrange::AgentOverlay*)` (not owned); statusText appends `cellStatusText` when an active lane exists.
   - `keyEquivalents()` returns the core table for the test.
3. **Agent overlay panel**: grid cells' `Qt::AccessibleTextRole` becomes `cellStatusText` (track, section, bars, work);
   `arrangementListing()` accessor; the grid's accessible description is the listing. Keyboard cell selection already
   lists the same ids as a click (currentCellChanged); the test proves it.
4. **Docs**: `docs/round3/ux/keyboard.md` gains an "Arrangement timeline keys (MG-531)" table equal to the core parity
   table (checked by the GUI test); capability-map rows; research note and sources S691, S692.
5. **Tests**:
   - `tests/core_standalone/accessible_arrangement_check.cpp` (Qt-free, every preset): parity table completeness, cell
     text for every fixture cell against the overlay's stored items, no overlay / empty cell / stale wording, listing
     contains every track and section and unscoped item, start-bar rule.
   - `tests/gui/test_accessible_arrangement.cpp` (RUN_SERIAL not needed: no studio window; offscreen widgets): for
     each pointer action, two views of the same document (one driven by QTest mouse, one by keys) reach equal state
     (focused marker, active track, selected tracks, range begin/end/tracks, viewport, signals); status text with an
     overlay; Ctrl+L listing; panel keyboard cell selection equals click; keyboard.md table equals the core table.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets/Test.
**Constraints**: mg_core Qt-free; no song writes; no network; never range-for over a temporary Result's value.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: wording and parity table in `arrange` (mg_core). |
| V Test-first | Planned: red-phase build before the header exists. |
| VI Honest claims | Pass: automated parity only; Narrator walkthrough owner-pending (MG-540). |
| VII Provenance | Pass: S691 (WCAG 2.1.1 Keyboard), S692 (WAI-ARIA APG grid keyboard interaction). |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/arrange/accessible_arrangement.h, src/arrange/accessible_arrangement.cpp (+ src/CMakeLists or arrange list)
src/gui/timeline_view.h/.cpp, src/gui/agent_overlay_panel.h/.cpp
tests/core_standalone/accessible_arrangement_check.cpp, tests/arrangement.cmake
tests/gui/test_accessible_arrangement.cpp
docs/round3/ux/keyboard.md, docs/round3/ux/capability-map.md, docs/round3/research/mg-531-accessible-arrangement.md
```
