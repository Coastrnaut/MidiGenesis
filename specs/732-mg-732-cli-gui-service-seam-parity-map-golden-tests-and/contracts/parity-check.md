# Contract: r6_cli_parity_check (MG-732)
| mode | args | test | output |
|---|---|---|---|
| map | <repo root> [--write] | governance.r6_cli_parity | `PARITY <kind> <detail>` per defect; `r6_cli_parity_check: OK map commands=<n> ia=<n> divergent=<n>` |
| golden | <repo root> <scratch> <transcript> | cli.r6_parity_golden | `GOLDEN <command> cli=<value> direct=<value> equal`; `PROBE export divergent: ...`; `r6_cli_parity_check: OK golden <n>` |
| execute | <midigenesis_ws|none> <repo root> <scratch> | cli.r6_parity_execute | `EXECUTE <command> (<script>) -> exit <n>`; `r6_cli_parity_check: OK execute <n>` |
| repeat | <midigenesis_ws|none> <repo root> <scratch> <transcript> | cli.r6_studio_repeat_identity | `REPEAT <script> -> exit a/b identical`; `DRYRUN <command> proposed=<h> committed=<h> equal`; `r6_cli_parity_check: OK repeat ...` |
Defect kinds: unmapped, stale, field, class, scan, golden_missing, report.

Script fixtures: `tests/cli/studio/parity/scripts/scripts.json` lists one script per seam command (plus `export`) with its documented exit code; each run gets a fresh folder with the script, `ops/`, the listed files, the seed song `seed.mgproj` written by the check and an empty output folder `pkg`.
