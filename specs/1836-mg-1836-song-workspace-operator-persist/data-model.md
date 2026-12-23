# Data model: MG-1836

- Index row: `path` (relative to the entry folder, no `..`), `sha256` (64 lowercase hex), `bytes` (decimal).
- Entry folder: the folder holding `songs/index.csv`; its path relative to the worktree root prefixes each row path.
- Result lines: `MISSING <rel> absent`, `MISSING <rel> sha256 differs`, `REFUSED <reason>`
  (`bad_args`, `malformed_index <rel>`, `holdout_path`, `missing_backup`, `overlap`, `remove_refused`),
  `song backup guard: OK <n> songs in <m> indexes`.
