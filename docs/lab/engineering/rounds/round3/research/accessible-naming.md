# MG-529 Accessible naming: research note

Round 3 research note. Access date for every source: 2026-11-30. Related: [keyboard.md](../ux/keyboard.md), [inventory.md](../../../../../../tests/resources/generated/engineering/rounds/round3/ux/inventory.md).

## Scope and non-goals

Scope: the names that assistive technology receives for buttons, toggles, fields, tables, tabs, the custom canvases, status labels, track rows (including track colour) and the studio dialogs. Non-goals: accessible notes in the piano roll (MG-530), live status announcements (MG-537), Narrator and Accessibility Insights runs (MG-540), and localization.

## Sources

| ID | Source | Used for |
|---|---|---|
| S496 | Microsoft, Expose basic accessibility information | every interactive element is named; no repeated role; name versus description; dynamic data |
| S497 | Qt, QWidget accessibleName and accessibleDescription | an explicit name replaces the text; the description adds context |
| S337, S340 | Qt accessibility and UI Automation (MG-308) | names reach UI Automation through QAccessible interfaces |
| S335 | WCAG 2.2 (MG-308) | A11Y-01 (1.1.1), A11Y-02 (1.3.1), A11Y-03 (1.4.1), A11Y-16 (4.1.2) |

## Method

The two new pages were each read once, read-only. Their rules were turned into scan rules (listed in src/gui/accessible_naming.h and specs/529-mg-529-accessible-naming/plan.md). The scan reads `QAccessibleInterface::text(Name)`, the value that Qt's UI Automation bridge exposes, not the widget property. It was run over the studio window, with every tabbed panel raised in turn, and over four studio dialogs. It also runs in the MG-119 smoke test and, as a spoken-name column with a computed gap, in the MG-302 inventory.

## Rules applied

- Every actionable control has a name of at least 2 characters that contains a letter, with no access-key marker and without the control type at the end (S496).
- Buttons in the same panel or dialog have distinct names.
- Tables and lists are named, and every visible column of a multi-column view has a heading (A11Y-02).
- Dialogs have a title and a name. Toggles expose their checkable state.
- Text labels speak their live text. A fixed caption set as the accessible name hid the text (S497). The first scan found at least 23 such status labels (20 in the window list before the output was truncated, plus 3 in dialogs), including session status, provider status, MGL status, budget, consent summary and the instrument-preview backend status. The label naming policy now moves every caption into the accessible description. It runs at polish time for the studio window and in the constructors of the stand-alone dialogs. One label is deferred to its owner: the instrument preview's backend status. That label sits in a panel that the concurrent playback work owns, and that work's own test still asserts the old caption name. The scan reports it as an explicit exclusion. If the defect disappears, the exclusion goes stale and fails the test. No owner file was edited.
- Track colour is never the only cue (A11Y-03). Each track-list row shows the MG-410 palette colour as a swatch, and its spoken text gives the track number, name, colour in words, pattern, role and states. Colour words are approximate. They are a hue family with "light" or "dark", computed in the Qt-free core (`midigenesis/pianoroll/naming.h`). The number and the pattern are the exact cues.

## Results (automated)

- Window: 296 actionable controls checked, 0 defects. Dialogs (wizard, extensions, keyboard shortcuts, consent): 29 controls, 0 defects.
- MG-302 inventory: 0 of 185 controls without an actionable spoken name. The inventory found one extra case that the scan treats as internal: the line edit inside the shortcut key editor, which is now named.

## Limitations

- Names were checked through Qt's interface on the offscreen platform. No screen reader was run (MG-540), and UI Automation clients may combine name, role and description differently.
- Colour words are an approximation. Two palette colours can share words, which is why the track number and the pattern remain the identity cues.
- Names that are acceptable by rule are not automatically clear to every person. No user study was done.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The rules come from platform and API documentation, and the results come from automated tests only.
