# MG-508 Selective acceptance: research notes

Round 3 research note (one file per feature). Sources S901 and S902 are registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; both were read live on 2026-12-01 as read-only page fetches. Claims are paraphrased.
Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S901 | Logic Pro 10.1 Help, Create and save comps | Quick Swipe Comping; Duplicate Comp; Create New Comp | Musicians assemble one comp by dragging across sections of several takes; earlier comps can be saved and named. | Accepting candidate material by track and bar range is a familiar studio idiom; the assembled result is shown before it is written. | Note-by-note picking; whole candidate only. | `core.selective_acceptance_standalone` |
| S902 | git-add, patch mode | OPTIONS -p; INTERACTIVE MODE (patch); EDITING PATCHES | Hunks are chosen individually after review and only the staged state changes; some hand edits produce patches that cannot apply or confusing staged states. | Musical dependencies of a partial patch (new track, changed chord, move across the boundary, locks, conflicts) are detected and the patch refused before writing. | Apply with a warning; silently widen the selection. | `core.selective_acceptance_standalone` |

## Design summary

- Preview = MG-384 three-way merge of the candidate restricted to tracks and bars, plus dependency checks; exact result
  hash and difference; nothing written.
- Acceptance = the person's compare-and-commit of exactly the previewed version (hash re-checked), approve decision naming
  the candidate, its content hash, the selection and the preview hash; no merge parent, so the rest stays available.

## Limitations

- The chord dependency rule is conservative (any changed chord in the selected bars); it does not judge harmonic fit.
- Conflicts are resolved in the existing merge dialog (MG-385), not in this flow.
