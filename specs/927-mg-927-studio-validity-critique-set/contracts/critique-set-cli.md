# Contract: `studio validity critique-set write|check` (MG-927)

Both commands need no song (`--input`/`--project` not used), print one mg.studio.cli/1 envelope with `--json`.

## write
`studio validity critique-set write --facts FILE --templates FILE --out DIR [--overwrite] [--dry-run] --json`

result: `{schema: "mg.studio.critique_set/1", action: "write", outcome: "written", statements: 600,
counts: {by_label, by_class}, set_sha256, manifest_sha256, files: [{name, format, bytes, sha256, written}]}`
(names statements.jsonl, README.md, manifest.json; never a path).

## check
`studio validity critique-set check --set DIR --templates FILE --json`

result: `{schema: "mg.studio.critique_set/1", action: "check", outcome: "matches"|"differs", problems: [string],
statements, counts, set_sha256 (regenerated), manifest_sha256 (of DIR/manifest.json)}`.

## Exit codes and errors
| exit | code | when |
|---|---|---|
| 0 | - | written; check ran (either outcome) |
| 2 | studio.usage.critique_set | missing option, positional words |
| 3 | studio.io.critique_set | an input file cannot be read |
| 4 | studio.parse.critique_set | facts or templates not JSON |
| 5 | studio.validation.critique_set | regeneration impossible (empty pool, 1,000 redraws, unknown slot) |
| 7 | studio.output.exists / studio.output.inside_project | output refused |

Side effect: check `read`; write `write` (files in --out only). Base revision: none.
