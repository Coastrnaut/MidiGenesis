# MG-527 Keyboard action map: research note

Round 3 research note. Access date for every source: 2026-11-30. Reference table: [keyboard.md](../ux/keyboard.md).

## Scope and non-goals

Scope: conventional keys, access keys, binding scopes, conflict detection and editable bindings for the current studio
window. The rules carry into the Studio 2.0 shell (MG-392+). Non-goals: keyboard editing of piano-roll notes (MG-530),
focus order (MG-528), accessible names (MG-529), multi-key bindings and command search.

## Sources

| ID | Source | Used for |
|---|---|---|
| S490 | Microsoft, Access keys design guidelines | unique access keys per scope, letter choice |
| S491 | Microsoft, Keyboard accelerators | scoped accelerators, first-match resolution, common keys, F6 panes |
| S492 | Qt, QShortcut | shortcut context, ambiguous activation, '&' mnemonics |
| S493 | Qt, QKeySequence | PortableText storage, Windows has no standard Quit key |
| S335, S336, S338 | WCAG 2.2, WCAG2ICT, Qt accessibility (MG-308) | A11Y-06 keyboard operation, A11Y-08 single-key shortcuts remappable |

## Method

The four platform and API pages were read once each, read-only. Their rules were checked against the MG-302 inventory,
which records two baseline conflicts (Alt+T used twice in the menu bar, and Generators Alt+E shadowing Edit) and 12 panels
that cannot be reopened. Each rule became a requirement and a test in specs/527-mg-527-keyboard-action-map.

## Decisions

- Every menu command needs an access key that is unique in its menu, and the menu bar needs unique keys too (S490).
  Tools keeps Alt+T by convention, and Transport moves to Alt+N.
- There are two scopes: the whole window and one panel (S491, S492). A window key overlaps every panel. A panel key
  overlaps only the same panel. Alt plus a menu-bar access key is never a valid binding.
- A conflicting assignment is refused and the message names the other command. The other command never loses its key
  silently, because Qt would otherwise fire neither command (S492).
- Overrides are stored as PortableText in per-user settings (S493). Bindings are preferences, never song data.
- Quit gets Ctrl+Q because Windows has no standard Quit key (S493). Alt+F4 stays the window manager's close.
- Single-key shortcuts (Space, period) stay, because they can be remapped and cleared (WCAG 2.1.4 via A11Y-08).

## Limitations

- The guidance is written for WinUI access keys. Qt menus behave similarly, but the pages do not cover Qt.
- Keyboard paths are proven by automated key events on the offscreen platform. Real Windows menus and screen readers
  were not exercised. The manual Narrator review belongs to MG-540.
- Letter choices follow convention. No study measured how memorable they are.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Design rules come from platform and API documentation.
Results come from automated tests only.
