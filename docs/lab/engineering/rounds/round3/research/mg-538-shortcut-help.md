# MG-538 Shortcut help: research note

Round 3 research note. Access date for the new source: 2026-12-01. Related: [keyboard.md](../ux/keyboard.md),
[keyboard-action-map.md](keyboard-action-map.md) (MG-527), [specs/538](../../../../../../specs/538-mg-538-shortcut-help/spec.md).

## Scope and non-goals

Scope: a searchable keyboard reference inside the studio and keys named in command tooltips, both following the live
key map and the application's language. Non-goals: editing keys (Tools > Keyboard shortcuts does that), printing,
translating the fixed widget rows.

## Sources

| ID | Source | Used for |
|---|---|---|
| S715 | Microsoft, Keyboard (Windows UX guidelines) | document shortcut keys in menus, tooltips and one Help article; F1 is Help; customisation for many keys |
| S491, S493 | Keyboard accelerators; Qt QKeySequence (MG-527) | scopes; NativeText key names translated in the "QShortcut" context |

## Decisions

- Help > Keyboard reference opens with F1 (S715). It is non-modal, so it can stay open while the person works.
- Rows come from the live MG-527 map, including the person's overrides. Keys use `QKeySequence::NativeText`, which Qt
  translates: with the German Qt translation, Ctrl reads "Strg". The piano-roll and focus keys are fixed rows. The
  test checks that the roll rows equal the keyboard.md table.
- Command tooltips say "<command> (<key>)" and follow remapping and clearing (S715 "Document all shortcut keys").
  Custom tooltips are left unchanged.
- Search matches every word of the query, case-insensitively, in section, command, keys and menu path. A count line
  says how many rows are shown.

## Limitations

- Only the German Qt translation was used in the test. Other languages rely on the same Qt mechanism.
- The fixed rows are English documentation text.
- S715 dates from Windows 7. Its keyboard guidance is used, not its visuals.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. Results come from automated tests only.
