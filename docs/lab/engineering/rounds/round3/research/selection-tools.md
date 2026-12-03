# Research notes: MG-419 Selection tools

Sources: S566, S567 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S566 Ableton Live 12 manual 10.5.2 | Click selects; dragging over notes or a timespan selects them; Shift adds/removes; keyboard Ctrl+Up/Down selects the nearest note and Shift extends; Ctrl+A all; Escape deselects | Rectangle lasso and time range, keyboard note cursor with extend, Escape clears | Click-only; polygon lasso | `core.pianoroll_selection`, `test_layered_roll_selection` |
| S567 Microsoft Win32 UX guide, List Views | Extended selection: Shift+click contiguous, Ctrl+click non-adjacent; show the number of selected items | Shift adds, Ctrl toggles; always-visible "N notes selected in M tracks" | Shift toggles (S566); count only on demand | Modifier tests; count drawn and described after each change |

Design notes (project decisions):

- "Lasso" is the rectangular rubber band used by common piano rolls; a free-form polygon is out of scope.
- The shared selection model (MG-434/435) gains a note-ID set so every view sees the same selected notes; the roll
  adopts only the notes it may edit and never re-publishes an adopted set (no feedback loop or overwrite).
- Keyboard and mouse equivalence is shown on reachable note-ID sets with a randomized driver (Qt-free), not by a user
  study.

## Limits

- No screen-reader session was run; the count is checked as drawn text and accessible description only.
