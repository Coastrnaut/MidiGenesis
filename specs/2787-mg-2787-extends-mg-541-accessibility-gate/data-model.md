# Data model: MG-2787

**CanvasTextRow**: text, x, y, ink (Rgba), under (Rgba), ratio (WCAG 2.2), below (ratio < 4.5).
**TabStop**: x, y (window coordinates, px) in Tab order. readingOrderUpMoves counts i -> i+1 (cyclic) with
y(i+1) < y(i) - tolerance.
**UiaElement**: path, role, name, help, visible, x, y, w, h, parent (index or -1), clipsChildren (bool).
**A11yFinding**: rule, path, detail.
