# Evidence: search for the RP-187 commit map

Run on 2026-12-12 on branch `chore/lane-d-cleanup` (base `db4cb7b6b`). Files with the sealed test-set name were left out.

**Result: there is no tracked commit map, there never was one in main's history, and nothing reads one. Nothing was
deleted.**

| Search | Scope | Hits |
|---|---|---|
| File names with "commit map", "sha map" or "RP-187" | tracked files | 0 maps; only the two spec folders `rp-187-commit-repoint` and this one |
| The same names, files ever added, deleted or renamed | all of main's history | 0 maps; one more file, `docs/lab/paper/findings/RP-187.tsv` (below) |
| Lines made of two full commit ids (text, JSON, CSV or table form) | tracked files | 0 |
| Lines made of two short ids (7 to 12 characters) | tracked files | 0 |
| "commit map", "old-to-new commit", "filter-repo" | `src`, `tools`, `tests`, `cmake`, `scripts`, `.github`, top-level CMake files | 0 |
| "commit map" | `docs`, `specs`, ledger, top-level pages | words only, no link and no file name |

- `RP-187.tsv` was a table of review findings (columns row_key, reader, source_path, lines, summary, ...), not a map. It left
  main earlier by an owner decision.
- `docs/lab/engineering/rounds/round6/id-map.json` maps feature ids, not commits. It is live and unchanged.
- `specs/rp-187-commit-repoint/status.md` says that the map was read from engineering's folder outside the repository and was
  not copied. `docs/lab/paper/README.md` and `docs/lab/round6/experiments-path-map.md` say that it was deleted on 2026-12-05.
- The other mentions are this feature's own records (ledger, backlog, reports) and an unrelated sentence in
  `specs/888-.../analysis.md`. None needs the "(git history)" mark: they name no file, and the map is not in git history.

Open for the lead: research ask LD-07 describes the map as kept outside the repository. This agent works only in its own
worktree and did not look for or touch such a copy.
