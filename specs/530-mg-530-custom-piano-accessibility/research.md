# Research: MG-530 Custom piano accessibility

## Decision 1: virtual child interfaces on the roll

- Decision: implement `QAccessibleInterface` for the custom-painted roll with one child interface per note in view,
  installed through `QAccessible::installFactory` (Qt accessibility for QWidget applications, S337; checklist
  A11Y-16).
- Rationale: one focus target and one selection; the screen reader's own item navigation works; matches the MG-308
  checklist design. Qt's Windows bridge maps interfaces to UI Automation elements (S340).
- Alternatives: a hidden QListWidget mirror (two selections and focus targets to keep in step, duplicated state);
  only a long accessible description (no per-note navigation, current state).

## Decision 2: child lifetime

- Decision: children are registered in Qt's accessibility cache (`registerAccessibleInterface`) keyed by note ID and
  deleted (`deleteAccessibleInterface`) when their note leaves the list; `isValid()` checks membership.
- Rationale: Qt's own virtual children (item views) use the same cache rule; a deleted interface can never describe
  another note (FR-008).
- Alternatives: creating a fresh interface per `child()` call (leaks, unstable identity).

## Decision 3: events

- Decision: Focus (with child index) for cursor moves; SelectionWithin for selection changes; ValueChanged on the
  roll and NameChanged for changed items after edits and scene changes. Keyboard focus is never moved.
- Rationale: UI Automation focus-changed and property-changed events (S340); WCAG 4.1.2 / 4.1.3 via A11Y-16/A11Y-17.
  Verified through `QAccessible::installUpdateHandler` in the test.

## Decision 4: wording

- Decision: pitch name and number first (the identity a musician scans for), then position, length, velocity, track,
  states. Length in beats of the meter at the start plus exact ticks.
- Rationale: a list item's name is its text label (UI Automation ListItem control type, S711), so the name carries
  all facts; pitch first because it distinguishes notes that start together; ticks keep the exact value.

## Sources (this feature)

- S710 Qt 6 `QAccessible` class reference: registerAccessibleInterface / deleteAccessibleInterface (cache ownership,
  ID reuse), updateAccessibility cost and `isActive()`, Event values Focus, SelectionWithin, NameChanged,
  ObjectReorder ("Qt does not use this event"), Announcement (Qt 6.8).
- S711 Microsoft UI Automation ListItem control type: Name from the item's text, IsOffscreen, SelectionItem pattern
  for selectable items, required focus-changed, name-changed and structure-changed events.

Decision 3 refinement after S710: membership changes are signalled with the roll's ValueChanged and the per-item
NameChanged events rather than ObjectReorder, which Qt does not use.

## Decision 5: cap

- Decision: 512 items, cursor note always included.
- Rationale: bounded work per query on dense views; keyboard cursor navigation still reaches every note.
