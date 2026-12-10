# Contract: `mg_evidence kit recipe-decide` and `kit recipe-callers`

## recipe-decide

```text
mg_evidence kit recipe-decide --table FILE --run-dir DIR --kind candidate|promote|demote|retire
    --recipe ID --version N --use-case ID --roles R1,R2 --reviewer ID --date YYYY-MM-DD --out RECORD.json
    [--grade technical|paired|listening] [--pair-with ID@N --differences TEXT --limitations TEXT]
    [--reason TEXT] [--callers FILE] [--migration FILE] [--score X]
```

- `--table` may name a missing file (empty table); it is replaced atomically on success.
- `--run-dir`: MG-1044 layout; every `index.csv` row is checked for path escape first (exit 7
  `evidence.kit.path_escape`), then presence, size and sha256; `attempts.jsonl` (if present) must have a terminal line
  for every attempt. Manifests are indexed `*.json` files with `"schema": "mg.recipe.compose/1"`.
- `--score` exists only to be refused (`recipe.lifecycle.bad_request`, FR-004); there is no delete option
  (`--delete` is refused as `recipe.lifecycle.no_delete`).
- `--out` must not exist (`recipe.lifecycle.exists`).
- Success: prints `decision <kind> <recipe>@<version> use_case=<id> status=<s> grade=<g> songs=<n> record=<file>`,
  exit 0. Refusal: `[code] field: message` on stderr, exit 5 (2 usage, 3 I/O, 4 parse, 7 path escape); table and
  record untouched.

## recipe-callers

```text
mg_evidence kit recipe-callers --root DIR --recipe ID --version N --out CALLERS.json
```

Scans `*.json` and `*.mgproj` under DIR (sorted, at most 10000 files, 8 MiB each, no symlink follow outside DIR);
writes `mg.recipe.callers/1`; prints `callers <recipe>@<version> scanned=<n> callers=<m>`; exit 0. Refuses an existing
`--out`.
