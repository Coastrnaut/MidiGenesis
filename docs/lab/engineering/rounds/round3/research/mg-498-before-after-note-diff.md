# MG-498 Before/after note diff: research notes

Round 3 research note. One new source (S881) and one registered source (S427) inform MG-498; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S881 | Git project, git-diff documentation | OPTIONS: --color-moved | Moved content is shown differently from added and removed content so relocation is visible. | A note keeping its ID but moving in time or track is one labelled change with its fields, not delete + insert. | Positional diff (rejected); colour-only marking (rejected). | `core.note_diff` track and start moves |
| S427 | W3C, Understanding WCAG 2.2 SC 1.4.1 Use of Color | Intent | Colour must not be the only visual means of conveying information. | Every change has a symbol cue (+ x ~ L), a word label and a pattern in the overlay; the legend is in words. | Colour-coded rows only (rejected). | `test_candidate_diff_panel` legend and row text |

Decisions without an external source:

- The list is built from the same MG-427 overlay entries, in the same order, so the drawn overlay and the list cannot
  disagree.
- Compared fields: track, start, pitch, duration, velocity (the overlay's fields); articulation and motif tags stay in
  the MG-383 version diff.

Limitations:

- The roll draws the "before" version; added notes appear only as overlay shapes and list rows.
- No human evaluation of readability; automation only.
