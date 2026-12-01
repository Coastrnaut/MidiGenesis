# Research: MG-415 Overlap selection

Notes: docs/round3/research/overlap-selection.md.

## Decision 1: Ambiguity stops the gesture and asks

- Rationale: the acceptance forbids ambiguous edits; S505 (prevent mistakes by making state visible before acting).
- Alternatives: silently use the front-most note (previous behaviour; ambiguous); edit all overlapping notes (surprising).

## Decision 2: Pick list follows the listbox keyboard pattern

- Rationale: S503 (WAI-ARIA APG listbox: Down/Up move focus, Home/End optional, selection on Enter here) provides a
  widely known keyboard model; Tab cycling is added because the list is a transient chooser, and Escape cancels.
- Alternatives: context menu (modal; harder to test offscreen and to announce consistently).

## Decision 3: Repeated click cycles

- Rationale: common drawing-tool convention for selecting objects under others; recorded as a project choice (the
  Inkscape keyboard reference describing it could not be retrieved by automated fetch and is not relied on).
