# Contract: r6_cli_parity_check (MG-732)
| mode | args | test | output |
|---|---|---|---|
| map | <repo root> [--write] | governance.r6_cli_parity | `PARITY <kind> <detail>` per defect; `r6_cli_parity_check: OK map commands=<n> ia=<n> divergent=<n>` |
| golden | <scratch> | cli.r6_parity_golden | `GOLDEN <command> cli=<hash> direct=<hash> equal`; `r6_cli_parity_check: OK golden <n>` |
| execute | <midigenesis_ws|none> <repo root> <scratch> | cli.r6_parity_execute | per script exit; `OK execute` |
| repeat | <midigenesis_ws|none> <repo root> <scratch> <transcript> | cli.r6_studio_repeat_identity | per script `identical`; dry-run vs committed; `OK repeat` |
Defect kinds: unmapped, stale, field, class, scan, golden_missing, report.
