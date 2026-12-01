# Implementation Plan: MG-530 Custom piano accessibility

**Branch**: worktree branch (spec dir `530-mg-530-custom-piano-accessibility`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Dependency and concurrency**: MG-529 is on main. MG-426..431 (drum lanes, proposal overlay, playhead, optional
accelerated backend, large-score performance, integration gate) are merged into this branch before implementation,
because they edit `LayeredRollWidget`. To keep merges small, this feature adds new files and only a few hook lines in
`pianoroll_raster.{h,cpp}`. The MG-526/531..534 agent owns the arrangement timeline, noncolour cues, contrast and DPI
files; none of them is edited here.

## Summary

1. **Qt-free wording and list** (mg_core, new `include/midigenesis/pianoroll/accessible_notes.h`,
   `src/pianoroll/accessible_notes.cpp`):
   - `positionWords(start, map)`: "bar B beat N" (1-based, meter-aware), plus ", tick T" when not on a beat.
   - `lengthWords(duration, start, map)`: beats of the meter at the start as a whole number or reduced fraction, then
     the ticks: "1 beat (480 ticks)", "1/2 beat (240 ticks)", "3 1/2 beats (1680 ticks)".
   - `describeNote(note, NoteWording, NoteStates)`: "C4 (60)[ drum], bar 1 beat 1, length 1 beat (480 ticks),
     velocity 96, track 1 Piano[, note cursor][, selected][, locked][, context, not editable][, outside the view]".
   - `accessibleNotes(scene, order, viewport, scope, selected, cursor, cap)`: notes of visible layers whose drawn
     rectangle intersects the view (interval index query, then rectangle filter), ordered by start, pitch descending,
     track, note ID; capped at `kMaxAccessibleNotes` = 512 (the cursor note always included, appended when outside).
   - `nextEditableLayer(order, from, step)`: Alt+Down/Alt+Up target (visible and editable, wrapping, song order).
2. **GUI accessibility** (new `src/gui/pianoroll_accessible.{h,cpp}`):
   - `RollAccessible : QAccessibleWidget` for `mg::gui::LayeredRollWidget`, role `List`, value = summary text,
     children = one `RollNoteAccessible` per entry of the widget's cached note list.
   - `RollNoteAccessible : QAccessibleInterface`, role `ListItem`; name from `describeNote`; rect = note rectangle
     clipped to the widget, mapped to global; states selectable / selected / focusable / focused / readOnly /
     invisible+offscreen (outside view); `isValid()` false once the note left the list; registered with
     `QAccessible::registerAccessibleInterface` and deleted when it leaves the list (never re-bound).
   - Factory installed once (`installRollAccessibility()`) from the widget constructor.
   - `notifyRoll(widget, RollA11yChange)`: Focus event with the cursor child index after a cursor move;
     SelectionWithin after a selection change; ValueChanged and NameChanged for edited items after an applied edit or
     scene change.
3. **Widget hooks** (`pianoroll_raster.{h,cpp}`, small): `accessibleNoteList()` (lazy cache, invalidated in
   `updateAccessibleText()` and `setScene`/`setViewport`/`setLayerOrder`), `accessibleSummary()`, notify calls in
   `handle()`, and Alt+Up/Down active-track switching with `activeTrackChanged(StableId)`.
4. **Docs**: keyboard.md piano-roll key table (every note operation), capability map row, UX inventory regenerated,
   research note `docs/round3/research/mg-530-custom-piano-accessibility.md`, sources S710..S711.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX, Qt 6 Widgets (QAccessible API, Qt 6.5+ baseline).
**Testing**: core check `core.pianoroll_accessible_notes` (all presets incl. core-only); QtTest
`test_layered_roll_accessibility` (offscreen; it does not start the studio window, so it need not be serial).
**Performance**: list build is O(notes in view + log n) through the interval index; cap 512 items.
**Threading**: UI thread only; nothing is persisted, no workspace write, no network.
**Constraints**: mg_core stays Qt-free; the cap is a constexpr checked with `static_assert` in the test.

## Constitution Check

- II (Qt-free core, offline): wording and list in mg_core with standard C++ only; GUI part in mg_gui. Pass.
- III (human control / durable edits): exposing items never edits; keyboard edits keep the existing single edit sink
  and one-edit-per-press rule. Pass.
- V (test-first): red-phase build log before the new headers exist, saved in `.autonomy/evidence/MG-530/`. Planned.
- VI (honest evidence): proof is through Qt's accessibility interface on the offscreen platform; no screen reader run
  is claimed (MG-540 owner pending). Pass.

Post-design re-check: unchanged, passes.

## Test design (oracle)

- Core: fixture song (meter 4/4 then 3/4 from bar 3, ppq 480; 3 tracks, one locked note, one note outside the view);
  expected strings written literally in the test (not produced by the function under test); list membership checked
  against a brute-force rectangle scan of all notes; ordering, cap (cap 2 with cursor outside), wrapping track switch.
- GUI: query `QAccessible::queryAccessibleInterface(roll)`: role, child count, child names = core oracle strings,
  rects inside the widget, states; update handler records events while key clicks drive cursor, selection, nudge,
  resize, velocity, create, delete and Alt+Down; focus widget unchanged; stale items invalid after scroll; locked
  refusal text; 0 pointer events in the keyboard script.

## Project Structure

```text
include/midigenesis/pianoroll/accessible_notes.h   (new)
src/pianoroll/accessible_notes.cpp                 (new)
src/gui/pianoroll_accessible.h / .cpp              (new)
src/gui/pianoroll_raster.h / .cpp                  (hooks)
tests/core_standalone/pianoroll_accessible_notes_check.cpp (new) + tests/pianoroll.cmake registration
tests/gui/test_layered_roll_accessibility.cpp      (new)
docs/round3/ux/keyboard.md, docs/round3/research/mg-530-custom-piano-accessibility.md, sources
```
