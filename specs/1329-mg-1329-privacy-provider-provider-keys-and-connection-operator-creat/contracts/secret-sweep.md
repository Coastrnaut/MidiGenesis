# Contract: `mg_evidence secret-sweep`

```
mg_evidence secret-sweep --repo <repo> --rev <rev> [--json]
```

- Lists the files of `<rev>` through the lane-files listing with sha256, drops every path containing "holdout" in any
  case, then reads each remaining blob once (`git cat-file --batch`) and scans every byte.
- Never reads the working tree, never enters a folder, never follows a link; a holdout path is never read or hashed.
- No skip by name or extension. Skips: `size_limit` (over 8 MiB), `unreadable`.
- Text output: one line per finding "<path>:<offset>: <kind>" (never the value), one per skip, then
  "secret-sweep: <result> listed=<n> scanned=<n> skipped=<n>".
- JSON: `mg.evidence.secret_sweep/1` (data-model.md).
- Exit: 0 clean, 5 found (wins over incomplete), 3 incomplete or io, 2 usage, 7 refused (the --repo path itself contains "holdout" in any case; nothing is listed).
