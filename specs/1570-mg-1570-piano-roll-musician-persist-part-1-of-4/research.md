# Research: MG-1570

- R1 AC-2 is likely met by MG-422 already (offsets are ticks, not grid steps). Decision: prove it with an off-grid, meter-change test before changing code; change code only if the test fails.
- R2 Several copies as one Create edit rather than an undo group: the edit path already makes one edit one undo step, so no new undo machinery is needed.
- R3 Ctrl-drag copy defers the Ctrl toggle of a selected note to release, the common DAW behaviour; alternative (Alt-drag) rejected because the ledger names Ctrl-drag and Alt on empty space already selects a time range.
- R4 Scale rows reuse `Viewport::rows` (MG-1503), so hit-testing, selection drop and scrolling already handle hidden rows.
