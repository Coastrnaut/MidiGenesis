# MG-387 History search: research notes

Round 3 research note (one file per feature). Source S870 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md; it was read live on 2026-12-01 as a read-only page fetch. Claims are paraphrased.
Nothing was downloaded or committed. MG-377 (S650, S652) and MG-383 sources cover the graph and the identity diff that
history search builds on.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S870 | Git, git-log | Commit Limiting; Commit Ordering; History Simplification | Limiting options narrow the listing when combined; the listing is newest first; a commit is shown for a path when it changed that path against its parent; --first-parent follows first parents only. | Filters combine by AND, order is the unique version sequence newest first, and instrument/section touch facts come from the change against the first parent. | OR across filter kinds; ordering by time (ties); touch facts against every merge parent. | `core.workspace_history_search_standalone` checkPlanted, checkSeeded |

## Design summary

- `HistoryIndex` (mg_core) holds one entry per retained version: MG-378 attribution (author kind, agent role, provider
  profile and model, operation, time), decisions recorded with the version (and `reject` when a proposal prepared on it
  was rejected) and touch facts from the MG-383 identity diff against the first parent: tracks (id, name, GM program)
  and sections (label, start bar) whose bar range contains a changed note or chord start, plus changed sections.
- Lookup lists per filter value (sorted sequences) and a (time, sequence) array; a query walks the shortest list
  newest first and probes the others by binary search, so it reads at most the matches of its most selective filter.
- `scanHistory` is the plain reference scan; the seeded test compares both on 200 random histories.
- The index is derived and never saved (no migration); `extend` adds new versions and refreshes decisions.
- Studio: Edit > Search history... (Ctrl+Alt+H), a read-only dialog.

## Limitations

- Touch facts are symbolic (identity diff); a tempo or key change is not attributed to an instrument or section.
- Timing is reported for this host only.
- Prompts, transcripts and candidates that never became versions are not searchable (MG-388 promotes candidates).
