# Research: keyboard use of the A/B panel

- **Decision**: Ctrl+P plays or pauses, Ctrl+. stops, Ctrl+T switches (as today) and Ctrl+Shift+A accepts. **Rationale**: none
  of them is used in `keyboard.md` or in the sources; Ctrl+. sits beside the studio's own Stop key (the full stop).
  **Alternatives**: Space (a button with the focus already uses it, and it is the studio's play key); plain letters (a
  number field would take them).
- **Decision**: accept uses `previewSelection` and `acceptSelection` for the whole song with chords and sections.
  **Rationale**: the decisions window uses the same two calls, so locks, newer edits and conflicts are judged once.
  **Alternatives**: the merge dialog of the Edit menu (it asks for the candidate again).
- **Decision**: the question can be replaced in tests, as in the run controls. **Rationale**: an offscreen test can answer
  without a window. **Alternatives**: a timer that presses a button in a message box (fragile).
- **Finding**: the dock gave every shortcut of the panel the same id; with four shortcuts each needs its own id.
- **Finding (T001)**: a search of `src/gui` and `keyboard.md` before the change found no use of Ctrl+P, Ctrl+. or
  Ctrl+Shift+A; Ctrl+T was already the switch key of this panel.
