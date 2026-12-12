# Contract: round wording check

```text
mg_repo_check round-wording --check [--ratchet FILE] [--base REV] [--root DIR] [--allow-list FILE ...] [--ledger-tool PATH]
mg_repo_check round-wording --lower-ratchet [--ratchet FILE] [same options]
```

- Default ratchet: `docs/lab/history-words/engineering-ratchet.tsv`.
- Exit 0: no area over its values and no raised value. Exit 1: an area over (prints `area lines=<n> allowed=<m>`,
  `paths=<n> allowed=<m>`, then each live `path:line: term`, changed files first) or `ratchet values only go down:
  <area> <old> -> <new>`. Exit 2: bad rules file, ratchet file or option.
- Under the value: prints `ratchet can be lowered: <area> <old> -> <new>`.
- All zero and no live match: prints `0 live round matches`.
- Stale allow-list rows: `stale allow-list row: <kind> <value>` (warning).
- `--lower-ratchet` writes only values that are lower than the current ones; never raises, never adds a non-zero row.
- CTest: `governance.no_round_wording` (real tree, base from `MG_ROUND_RATCHET_BASE` or HEAD) and
  `governance.no_round_wording_planted`.
