# Research: MG-528 Focus traversal

Inputs: MG-308 checklist A11Y-07, A11Y-10, A11Y-11, A11Y-12 and A11Y-23 (S335). New sources: S494 (Qt keyboard focus in widgets), S495 (Microsoft keyboard accessibility) and S491 (F6 and Shift+F6 as common accelerators).

- Decision: region-ordered Tab through a window-level `focusNextPrevChild` override. Rationale: Qt's default order follows construction (S494). The studio's panels rebuild child widgets (track rows, generator parameters), so a one-time `setTabOrder` would decay. Computing the order live at each Tab keeps it correct. Alternatives: `QWidget::setTabOrder` at build (rejected because dynamic children are appended at the end of the chain), or a tab index per widget (Qt has none).
- Decision: F6 and Shift+F6 move between regions. Rationale: Windows convention, and the F6 target regions should be named (S491, S495). Alternative: Ctrl+Tab (rejected because it is reserved for tab widgets).
- Decision: text areas use Tab-moves-focus and item views drop Tab cell navigation. Rationale: otherwise Tab inserts a tab character or walks every cell, which is a trap or near-trap (A11Y-07). Qt notes that text editors needing Tab are the exception (S494). The studio has none.
- Decision: the custom canvases draw a 2 px outline in the palette highlight colour. Rationale: standard controls get a focus frame from the style, but custom-painted widgets must draw their own (S495, A11Y-11). Measuring the outline's contrast belongs to MG-533.
- Decision: floating docks are excluded from regions. Rationale: they are separate windows, and Tab cycles inside them under Qt's per-window chain.
