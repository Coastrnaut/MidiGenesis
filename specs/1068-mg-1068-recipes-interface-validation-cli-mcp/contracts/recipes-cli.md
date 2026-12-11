# Contract: `midigenesis recipes`

```
midigenesis recipes list [--json]
midigenesis recipes show ID [--json]
midigenesis recipes validate (ID | --file PATH) [--json]
midigenesis recipes compose (ID | --file PATH) [--seed N] [--tempo BPM] [--title T] [--out FILE.mid] [--manifest FILE.json]
```

- `list`: one line per recipe `ID\tvN\tNAME\tROLES(comma)\tUSE_CASE`, then `N recipes`; `--json`: `{"schema":"mg.recipe.list/1","recipes":[{id,version,name,use_case,roles}]}`.
- `show`: the `mg.recipe/1` document (`--json`, two-space dump) or a readable summary (the `list` line, then `tempo MIN/DEFAULT/MAX key TONIC SCALE meter N/D form FORM`,
  then one `role ROLE strategy=.. instrument=.. range=L..H min_energy=E` line per role); a migration prints
  `migration: OLD -> NEW (REASON)` first (on stderr when `--json`).
- `validate`: `valid ID vN` (exit 0) or one line per finding `[CODE] FIELD: MESSAGE` then `invalid: K findings` (exit
  5); `--json`: `{"schema":"mg.recipe.validation/1","valid":bool,"findings":[{code,field,message}]}` (exit 0/5).
- `compose`: prints `recipe ID vN seed=S tempo=T bars=B tracks=K`, one `role ROLE strategy=.. notes=.. range=L..H
  actual=a..b moves=m` line per role, any `fallback: ...` lines, `wrote FILE` and `manifest FILE`; without `--out`
  nothing is written (summary only).
- Exit codes (core/exit_codes.h): 0 ok, 2 usage (unknown subcommand/option, missing value, both ID and --file), 3 I/O
  (read/write), 4 parse (not JSON, too large, duplicate key), 5 validation, unknown id or tempo outside the recipe range,
  6 composition failure.
- Never contacts a provider or the network.
