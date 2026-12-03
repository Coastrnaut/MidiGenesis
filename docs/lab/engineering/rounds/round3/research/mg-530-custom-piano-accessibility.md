# MG-530 Custom piano accessibility: research note

Round 3 research note. Access date for every new source: 2026-12-01. Related: [keyboard.md](../ux/keyboard.md),
[accessibility.md](accessibility.md) (MG-308 checklist A11Y-06, A11Y-13, A11Y-16), [specs/530](../../../../../../specs/530-mg-530-custom-piano-accessibility/spec.md).

## Scope and non-goals

Scope: the layered piano roll's notes for assistive technology (identity, position, pitch, length, velocity, track,
state) and keyboard paths for every note operation. Non-goals: the arrangement timeline (MG-531), live status
announcements beyond the roll's own events (MG-537), Narrator and Accessibility Insights runs (MG-540, owner pending).

## Sources

| ID | Source | Used for |
|---|---|---|
| S710 | Microsoft, ListItem control type (UI Automation) | name from the item text, IsOffscreen, SelectionItem for selectable items, focus/name/structure events, arrow-key navigation between items |
| S711 | Qt, QAccessibleInterface class | virtual sub-element children, invalid children, screen-coordinate rect and childAt, isValid |
| S609 | Qt, QAccessible class (MG-525) | registerAccessibleInterface / deleteAccessibleInterface cache ownership, isActive before costly notifications, event values |
| S337, S340 | Qt accessibility for widgets; UI Automation overview (MG-308) | interfaces reach UI Automation through Qt's bridge |

## Method

The two new pages were each read once, read-only. Their rules became the item design (role List with ListItem
children, names, states, events) and the tests in `tests/gui/test_layered_roll_accessibility.cpp`. The wording is
computed in the Qt-free core (`midigenesis/pianoroll/accessible_notes.h`) and checked against literal expected strings
in `core.pianoroll_accessible_notes`, including a 4/4 to 3/4 meter change and a drum track.

## Decisions

- Virtual children instead of a mirrored list widget: one focus target and one selection; the cursor and selection
  stay the MG-419 gesture state (S711).
- Item identity is the note ID. Items are registered in Qt's cache and deleted when their note leaves the view or the
  song; a deleted item is never re-bound to another note (S609, S711).
- Names carry all facts, pitch first, because a list item's name is its text (S710). Length is in beats of the meter
  at the note's start plus exact ticks.
- The cursor note stays listed when it is scrolled away and is marked offscreen (S710 IsOffscreen), so the edit
  target is never lost. At most 512 notes in view are listed, earliest first; the roll's value says when the cap applies.
- Events only while a client is active (S609): Focus with the cursor item after a cursor move, SelectionWithin after a
  selection change, NameChanged for changed items, ValueChanged on the roll. Keyboard focus never moves.
- Alt+Down / Alt+Up switch the active track inside the roll (previously Alt+Up/Down fell through to the plain pitch
  nudge, which stays on Up/Down).

## Limitations

- Verified through Qt's accessibility interface on the offscreen platform. No UI Automation client, Narrator or
  Accessibility Insights was run; how a screen reader voices list items and value changes is not claimed (MG-540).
- The roll does not implement Qt's selection interface, so clients see selection through item states and events only.
- Locked and context notes are reachable by screen-reader item navigation but not by the keyboard note cursor, which
  visits editable notes only (MG-419 behaviour, unchanged).
- English wording only.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Design rules come from platform and API
documentation; results come from automated tests only.
