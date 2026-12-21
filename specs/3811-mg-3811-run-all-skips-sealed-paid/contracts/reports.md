# Contract: reports of a full run with skipped entries (MG-3811)

| Where | What is added |
|---|---|
| `run-all` output and `summary.json` | `coverage` (data-model.md); `counts` keep their meaning |
| `selfcheck.json`, check `results_complete` | "`X` of `N` entries complete, `K` not run" in place of "`N` entries complete" |
| `bundle-manifest.json`, `bundle` output | `coverage`; the content files, and so the content root rule, are as before |
| `reproduce` report | `coverage` of the rerun; `compared.lines_left_out`; `compared.entries` counts compared entries only |
| `reproduce --track` report | `skipped`: the ids with reasons; no label for them |
| `release-manifest.json` | `run.coverage`, `reproduce.coverage` when a rerun was made; a skipped row has `result` `not_run`, its reason, and null `outcome`, `p_raw`, `adjusted_p`, `round_adjusted_p` |
| release `README.md` | "- Entries: 38 of 42 ran, 0 reused, 4 skipped (E43: holdout_sealed; ...)"; the reproduce line speaks of the entries that ran, not of every number |
| `release assemble` output, `release check` findings | `coverage` |

| Refusal | Exit | Code |
|---|---|---|
| a named entry or a dependency of it is sealed or paid | 7 | `evidence.refused.sealed`, `evidence.refused.paid` (MG-2084) |
| `--resume` of a folder that holds a record of an entry skipped now | 7 | `evidence.refused.skipped_record` |
| the sealed list is missing or damaged | 7 | `evidence.refused.sealed_list` (MG-2084) |

No option is added. Exit codes of `run-all`, `reproduce` and `release` are unchanged.
