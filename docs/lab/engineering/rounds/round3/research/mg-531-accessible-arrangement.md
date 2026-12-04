# MG-531 Accessible arrangement: research notes

Round 3 research note for keyboard parity and textual task status in the arrangement timeline. Two new sources (S690,
S691) and one registered source (S336) inform MG-531; all are recorded in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S690 | W3C WAI, Understanding SC 2.1.1 Keyboard (WCAG 2.2) | Success Criterion, Note 1; Intent | All functionality operable through a keyboard interface, without specific keystroke timings; only path-dependent functions are exempt. | Comparing the end state of each pointer gesture with its keys on two views of one song proves "same actions as the graphical timeline". | Key list only (rejected); a separate accessible list view (rejected: two places to keep consistent). | `test_accessible_arrangement`; `core.accessible_arrangement` |
| S691 | W3C WAI, ARIA Authoring Practices Guide, Grid pattern | Keyboard Interaction For Data Grids | Arrows move one cell and stop at the edges; Shift+arrow extends the selection; the grid is one tab stop. | A familiar grid convention makes the timeline keys predictable. | One focusable widget per cell (rejected: does not scale). | `test_accessible_arrangement` (edges, Tab leaves) |
| S336 | W3C, WCAG2ICT Group Note | Applying SC 2.1.1 to non-web software | WCAG success criteria can be applied to desktop software as design targets with stated substitutions. | Treating WCAG as a design target for a Qt desktop widget, not a conformance claim. | Claiming conformance (rejected). | Evidence README wording |

Decisions without an external source:

- Arrow browsing never changes the selection; Enter or Space commits it (the click does both at once). The end state is compared, not the number of notifications.
- The task status comes only from the MG-444 overlay (stored status words, exact counts); the timeline never invents a status and says when no workspace overlay is available.
- Overview click and wheel have no identical-offset keyboard equivalent; their end state is "the target position is visible and follow is suspended".

Limitations:

- Automated parity in Qt on the offscreen platform; no Narrator or Accessibility Insights session was run (MG-540, owner-pending).
- English wording only.
