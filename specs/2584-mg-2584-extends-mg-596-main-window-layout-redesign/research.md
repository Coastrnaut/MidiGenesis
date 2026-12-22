# Research: MG-2584

## R1 Simple Arrange default
- Decision: add `instrumentBrowserDock` to `defaultPanels(Arrange, Simple)`. It is already a Simple item (src/shell/levels.cpp simpleItems), and Professional Arrange already lists it, so the core rule "Simple is a subset of Professional" holds.
- Saved layouts: restoreState of a saved key wins, as today; no `kLayoutVersion` change (a change would discard every saved layout).

## R2 Page minimum
- Decision: on `pages_->currentChanged`, set `QSizePolicy::Ignored` on every non-current page and restore `Preferred` on the current one, then `updateGeometry()`. QStackedWidget's minimum is the maximum of its children's minimum hints unless their policy is Ignored.
- Alternative: macOS-only margins (docs/lab/macos.md option 2) rejected: treats the symptom on one platform.
- Hidden pages keep their widgets and state; only their size request is ignored.

## R3 Edit top row overlap
- Decision: the RollResizeBar corner widget moves the buttons that do not fit into a "More" tool button with a menu holding the same QActions (same names, same shortcuts). Width check: corner width + tab bar minimum <= row width.
- Alternative: shrinking button text rejected (clarification Q1).

## R4 Header elision
- Decision: `horizontalHeader()->setTextElideMode(Qt::ElideRight)` and a per-section minimum width; header items get `setToolTip` and the accessible text of the full label. The MG-534 clip scan treats elided text with full tooltip as not clipped (same rule as FitLabel).

## R5 Named Compare views
- Decision: the test holds the literal list browser, diff, side_by_side, ab, metrics, notes, preferences, ranking, revision, opens each through the Panels anchor (MG-597 `panelRequestedFromPage("dockCompare")` then the tab by its catalogue name) and checks the visible tab's text.
