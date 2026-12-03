# MG-499 Side-by-side roll: research notes

Round 3 research note. One new source (S882) and one registered source (S427) inform MG-499; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S882 | Microsoft, VS Code docs: Staging and committing changes | Review changes with the diff editor; Accessible diff viewer | Two versions side by side (or inline when narrow), next/previous change navigation, and an accessible keyboard diff viewer. | Base and candidate rolls move as one and keep a textual equivalent; neither can be edited. | Overlay only (MG-498 keeps it); unsynchronized rolls (rejected). | `core.compare_sync`, `test_side_by_side_panel` |
| S427 | W3C, Understanding WCAG 2.2 SC 1.4.1 Use of Color | Intent | Colour is never the only cue. | Each roll is labelled in text ("Base:", "Candidate:"), selections without a counterpart are listed in words. | Colour-coded frames only (rejected). | `test_side_by_side_panel` labels and selection text |

Decisions without an external source:

- Synchronization in ticks (the roll's axis), so bars line up even when tempo maps differ.
- Promotion is only a confirmed request; the existing approval path (MG-454 decision, MG-329 compare-and-commit) stays
  the single authority and still refuses stale candidates.

Limitations:

- Rolls are stacked vertically; no layout preference is stored.
- No human evaluation of the layout; automation only.
