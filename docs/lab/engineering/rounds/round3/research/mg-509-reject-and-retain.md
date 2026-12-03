# MG-509 Reject and retain: research notes

Round 3 research note (one file per feature). Source S903 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-12-01 as a read-only page fetch. Claims are paraphrased.
Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S903 | Nielsen Norman Group, User Control and Freedom (2020) | Support Undo; Ensure Undo Is Discoverable; Allow Users to Easily Cancel an Action | People should be able to back out of unwanted states and recover from mistakes quickly; undo should exist and be discoverable. | A rejection that only records a decision, keeps the music and can be withdrawn lets musicians triage candidates without fear of loss. | Delete on reject; hide without a record. | `core.candidate_rejection_standalone` |

## Design summary

- Rejection and restoration are append-only records; the disposition is their fold; the material is never touched.
- Removal only through the explicit MG-389 cleanup of a previewed plan; rejection records survive it.

## Limitations

- Practitioner guidance, not a study of music tools; no human evaluation was performed.
- Restoring removed material is not possible (backups are a separate feature).
