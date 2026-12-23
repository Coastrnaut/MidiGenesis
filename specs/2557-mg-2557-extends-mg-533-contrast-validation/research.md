# Research: MG-2557

## R1 Measuring drawn text
- Decision: render the widget (`QWidget::grab`), inset 4 px, face = most frequent colour, text = the colour with the highest contrast against the face; unrounded ratio. Same method as MG-533's `renderedTextContrast`, moved into a Qt-free function over a pixel grid so it is one rule.
- Rationale: glyph stems reach the full text colour; the method is already accepted by MG-533's rendered-controls test.
- Alternatives: reading palette roles (MG-533, misses styles and local overrides); OCR (not available offline, not deterministic).

## R2 Focus and selection indicators
- Decision: render the control unfocused and focused (or row unselected and selected). Changed pixels are the indicator. Pass when at least `min(width, height)` changed pixels reach 3:1 against the unfocused pixel at the same place (a line along one short side at least). Reported ratio: the median ratio of the changed pixels that reach 3:1, and the count.
- Rationale: follows the "focus appearance" idea (indicator area contrasted with the unfocused state) without claiming that criterion.
- Alternatives: max ratio of any changed pixel (a single anti-aliased pixel would pass); whole-perimeter rule (style dependent, too strict for line edits).

## R3 Current tab indicator
- Decision: in the current tab's rectangle, the current tab is marked when its face differs from the unselected face by 3:1, or when some pixel row holds a contiguous run of at least 60 % of the tab width at 3:1 against the unselected face (letters break a glyph row; a summed count let a 7-letter label reach 55 %) (an underline or edge line). Text glyphs never fill 60 % of one row.
- Alternatives: comparing the same tab rendered unselected (needs reordering tabs, changes state).

## R4 Planted variants
- Decision: each planted slot builds the fault inside a real studio window (a faint label via a local palette, a focus-less control, a tab bar with a faint text colour, a tab bar whose current tab is drawn like the others via a style sheet) and asserts: the new check reports it, and `contrastAudit(w.palette(), theme)` (MG-533's passed check) has no failing row.

## R5 Pages
- Decision: `shell::kWorkspaces` via `StudioShell::switchTo`, as MG-2787's scans do; level 0 (the default level). Text widgets: QLabel with text, QAbstractButton with text, QLineEdit, QComboBox, QGroupBox title, each shown, enabled, at least 10 x 10 px, with a visible region.
