# Research: MG-531 Accessible arrangement

## Decision 1: Parity judged on end state
- **Decision**: For each pointer action, compare the end state reached by pointer and by keys on two views of the same song.
- **Rationale**: WCAG 2.1.1 (S691) requires all functionality operable through a keyboard interface, without requiring specific timings; equal end state is the observable form of "same actions".
- **Alternatives**: Listing keys only (rejected: does not prove equivalence).

## Decision 2: Grid-style navigation
- **Decision**: Arrows move within the dimension (sections Left/Right, lanes Up/Down), Ctrl+arrows extend selection / move a cursor, Enter/Space activates, Esc clears, Tab leaves the widget.
- **Rationale**: The WAI-ARIA APG grid pattern (S692) uses arrow keys inside a composite widget and Tab to leave it, with modifier keys for selection; desktop users of grids expect this. No keyboard trap (MG-528).
- **Alternatives**: One focusable widget per cell (rejected: per-item widgets are forbidden in the roll/timeline design and do not scale).

## Decision 3: Status words from the stored overlay only
- **Decision**: The cell text is composed from the MG-444 overlay (stored statuses, exact counts).
- **Rationale**: Round 3 forbids invented progress; the overlay is already the authority.

## Sources
- S691 Understanding SC 2.1.1 Keyboard (WCAG 2.2), W3C.
- S692 WAI-ARIA Authoring Practices Guide: Grid pattern, keyboard interaction.
- Reused: S335 (WCAG 2.2), S338 (Qt accessibility), S512 (overview first, MG-436).
