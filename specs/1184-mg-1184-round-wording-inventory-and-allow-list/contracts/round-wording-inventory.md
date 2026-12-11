# Contract: `mg_repo_check round-wording`

```text
mg_repo_check round-wording --inventory [--out FILE] [--root DIR] [--allow-list FILE ...] [--ledger-tool PATH]
mg_repo_check round-wording --summary [same options]
mg_repo_check round-wording --write-baseline FILE [same options]
mg_ledger [--root DIR] registration-paths
```

- Default allow-lists: `docs/lab/history-words/research-allow-list.tsv` and `engineering-allow-list.tsv` under the root;
  `--allow-list` replaces them (repeatable).
- Inventory output: header `area\tpath\tline\tkind\tterm\tclass\treason`, rows as data-model.md.
- Summary: one line per area `area live_lines=<n> live_files=<n> live_paths=<n> distinct_lines=<n>`, then `total ...`.
- Exit codes: 0 completed (any live count), 2 bad allow-list, term file or option (one message per problem).
- Reads only; writes only `--out` or the baseline file.
