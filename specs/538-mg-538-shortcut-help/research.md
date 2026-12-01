# Research: MG-538 Shortcut help

## Decision 1: one reference plus tooltips

- Decision: a single searchable reference (Help > Keyboard reference, F1) and the current key in each command's
  tooltip.
- Rationale: Microsoft's keyboard guidelines (S715, "Shortcut keys") say all shortcut keys should be documented in menu
  bar items, toolbar tooltips, and one Help article listing all shortcut keys. They also say F1 displays Help
  ("Choosing shortcut keys").
- Alternatives: only keyboard.md (outside the program); a printable sheet (not live).

## Decision 2: live keys in native, translated names

- Decision: rows come from the live MG-527 map (overrides included). Key text is
  `QKeySequence::toString(NativeText)`. Qt translates "Ctrl", "Shift" and similar in the "QShortcut" context (S493).
- Rationale: the acceptance asks for the actual mappings and locale. Stored PortableText is for files (S493).
- Limitation: S715 says shortcut keys themselves are not localized. Only their displayed names are translated.

## Decision 3: fixed widget keys

- Decision: the layered roll's note keys and the focus keys are listed as fixed rows. The roll rows must equal the
  keyboard.md table, which the test enforces.

## Sources

- S715 Microsoft, Keyboard (Windows UX guide; Win32 apps), sections "Shortcut keys" and "Choosing shortcut keys".
- S491 (keyboard accelerators) and S493 (QKeySequence) from MG-527.
