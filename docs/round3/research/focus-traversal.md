# MG-528 Focus traversal: research note

Round 3 research note. Access date for every source: 2026-11-30. Reference: [keyboard.md](../ux/keyboard.md#focus-regions).

## Scope and non-goals

Scope: the logical Tab order, keyboard traps, F6 pane jumping and visible focus for the current studio window and its
three studio dialogs. The Studio 2.0 workspaces (MG-392+) register with the same region model. Non-goals: piano-roll
note focus (MG-530), accessible names (MG-529) and measured indicator contrast (MG-533).

## Sources

| ID | Source | Used for |
|---|---|---|
| S494 | Qt, Keyboard Focus in Widgets | default construction order, setTabOrder, text editors and Tab |
| S495 | Microsoft, Keyboard accessibility | visual tab order, F6/Shift+F6 panes, composite controls, focus indicators |
| S491 | Microsoft, Keyboard accelerators | F6 and Shift+F6 as the common pane accelerators |
| S335 | WCAG 2.2 (via MG-308) | A11Y-07 (2.1.2), A11Y-10 (2.4.3), A11Y-11 (2.4.7), A11Y-23 (3.2.1) |

## Method

The two new pages were read once each, read-only. Their rules were mapped to the MG-308 checklist items and checked
against the studio's widget construction in src/gui (docks, splitter, panels that rebuild children). Each rule became
a requirement and an offscreen QtTest in specs/528-mg-528-focus-traversal.

## Decisions

- Tab order is computed live by region. Construction order (S494) would put the Tracks panel after the editors, and the
  rows that panels rebuild would end up at the end of the chain.
- F6 and Shift+F6 move between regions (S491, S495). Each region is a named dock or editor, so it has an accessible name.
- Tables and lists leave on Tab and use the arrow keys inside, following the composite-control guidance (S495). Text
  areas move focus on Tab, because no studio editor needs literal tab characters (S494).
- The custom canvases draw a 2 px highlight outline while focused (S495, A11Y-11).
- The scan for traps found one real trap and it was fixed: the key-sequence editor in the shortcuts dialog recorded
  Shift+Tab. It now moves focus on Tab and Shift+Tab, both reserved keys under MG-527.

## Limitations

- The scan runs on the offscreen platform. A real desktop, Narrator and high-DPI scaling were not exercised (MG-540).
- The contrast of the focus outline is not measured here (MG-533).
- The order is a design choice based on the layout. No study checked that users expect it.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Design rules come from platform and API documentation.
Results come from automated tests only.
