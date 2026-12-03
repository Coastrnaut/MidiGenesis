# MG-385 Three-way conflict UI contract: research notes

Round 3 research note (one file per feature). New source S733 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). Claims are paraphrased. Nothing was
downloaded, copied or committed; no UI code or artwork was reused.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S733 | VS Code documentation: Merge conflicts | Use the 3-way merge editor; Accept changes in the merge editor; Manual edits; Alternative layouts | The editor shows incoming and current side by side with the result below, can show the common base, offers per-conflict acceptance of either side or both, manual editing, and a count of unresolved conflicts. | Showing base, current and incoming per conflict with explicit per-row choices (keep current by default, take incoming, take base, manual) lets the person decide without automatic overwrites. | Two-way view without the base; automatic resolution. | `core.workspace_merge_conflicts_standalone`, `test_studio_merge` |

## Design summary

`conflictRows(staged)` turns each MG-384 conflict into a row with a stable key, a plain title, a reason sentence and
base / current / incoming text; plan rows and lock rows offer keep current only. Rows follow the staged deterministic
order. `resolveConflicts` requires exactly one allowed resolution per row, applies the chosen values with MG-384's
applier, rebuilds the envelope over the current version and re-checks locks; it writes nothing. Without a common
ancestor MG-384 refuses before any row exists. The studio merge dialog (source, scope, Prepare, a six-column table,
Merge) implements the contract with keyboard access and accessible names.

## Limits

Product documentation describes features, not measured usability. The studio shows text rows, not a visual piano-roll
merge editor. Manual values are available in the contract; the dialog offers the three fixed choices.
