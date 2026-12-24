# Research: MG-2432

## R1. Track header
- Decision: the Tracks dock rows (lead ruling 2026-12-22).
- Alternatives: the Arrange timeline lane header, whose "S" badge `fitLabel` cuts at narrow widths (src/timeline/render.cpp:192-194); the ruling chose the dock.

## R2. Measuring "shown"
- Decision: the Solo cell widget's rectangle inside the dock's visible viewport, at scroll 0, at both MG-311 sizes, plus a pointer and a keyboard toggle.
- Rationale: MG-534's clip scan skips controls in item views, so it cannot see a scrolled-out column; a geometric check on the real window is the user's way.
- Alternatives: a screenshot comparison (brittle across styles and fonts).

## R3. When a drag survives
- Decision: same scope token, same notes and lock state of every in-scope track, same time map, same isolated bars.
- Rationale: lead ruling; the time map is added because a tempo or metre change moves the drawn notes under the pointer (conservative, reversible).
- Alternatives: keep the drag on every change and re-check at release (would land drags on notes that moved); compare whole songs (would end the drag on every unrelated change, the fault itself).

## R4. Where the decision lives
- Decision: the editor (`LayeredRollEditor::refresh`) decides; the widget only obeys a flag.
- Rationale: the editor has the old and new song; the widget has only scenes. MG-2161 stays where it is.

## Places (moved from spec.md)

- Tracks dock rows: src/gui/editors.cpp:340-420; its scroll area: src/gui/mainwindow.cpp:447-480; the clip scan skips item views: src/gui/clip_scan.h:5.
- The roll is rebuilt on every song change (src/gui/pianoroll_edit.cpp:339); scene and edit scope end a held drag (src/gui/pianoroll_raster.cpp:322 and 845, "MG-421: a song change ends a drag").
