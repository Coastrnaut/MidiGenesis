# Research: MG-2789

## R1 Where the history lives
- Decision: Qt-free `mg::shell::PaletteHistory` in palette.h/.cpp; the studio stores its encoded text in the window's settings file under `palette/history`.
- Rationale: ranking is testable without Qt (constitution II); the settings file is already per user and per test (temporary dir), like the keyboard overrides (`keymap/`).
- Alternatives: a separate JSON file (another file to manage, rejected); the song workspace (history is not song state, rejected).

## R2 Ranking rule
- Decision: empty query: available, recent position, use count desc, menu order. Non-empty query: available, score desc, use count desc, menu order.
- Rationale: keeps MG-401's deterministic text ranking (contract palette-contract.md) as the primary key, so existing tests that pin first results stay green; recency matters most when nothing is typed.
- Alternatives: add a use bonus to the score (would lift weaker matches above better ones, rejected).

## R3 Encoding
- Decision: one line `v1;r=<id>,<id>;u=<id>:<n>,<id>:<n>` with ids restricted to `[A-Za-z0-9_:/.-]` (entry ids and catalogue ids use only these); any other shape decodes to an empty history.
- Rationale: readable, versioned, trivially validated without a parser library.

## R4 Focus after opening a panel
- Decision: palette_routes gains `panelWidget(w, item)` using the same resolution as `resolvePanel` (hub view, dock, tab page, class widget); after a successful panel open the palette focuses the first focusable descendant of that widget (or the widget itself) instead of restoring the previous focus.
- Rationale: one resolution, so the focus target cannot disagree with what was opened.

## R5 AC-3 proof
- Decision: register existing cases as `backlog.r8_516.ac03_f1_reference_lists_live_map` (test_shortcut_help rowsMatchLiveMap), `backlog.r8_516.ac03_shortcut_refusals` (test_keyboard_action_map assignClearResetAndRefusals). F1 binding is asserted in the new focus test (actionKeyboardReference shortcut == F1).
