# Research notes: MG-415 Overlap selection

Sources: S503, S505 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S503 WAI-ARIA APG Listbox, Keyboard Interaction | Single-select listbox: arrows move focus, Home/End optional, type-ahead recommended; selection may follow focus but that can hurt accessibility | Pick list = focusable list with arrows/Tab/Home/End, Enter picks, Escape cancels; note selection changes only on Enter/click | Context menu; selection follows focus | `core.pianoroll_overlap` cycling; `test_layered_roll_overlap` keyboard-only workflow |
| S505 NN/g Avoiding Conscious Mistakes | Make state visible before acting; preview; confirm consequential actions sparingly | Never guess which overlapping note to edit; ask once, then edit the chosen note | Silent front-most choice | Randomized: no edit targets an unselected note |

Design notes (project decisions):

- Repeated click at the same position cycles the highlighted candidate. This follows a convention of drawing tools;
  the Inkscape keyboard reference describing "select under" could not be retrieved by automated fetch (HTTP 403) and
  is not relied on.
- Type-ahead is not implemented: entries start with "Note <id>", which makes type-ahead of little use; recorded as a
  limitation.

## Limits

- No screen-reader session was run; accessibility is checked by automated keyboard tests and accessible names only.
