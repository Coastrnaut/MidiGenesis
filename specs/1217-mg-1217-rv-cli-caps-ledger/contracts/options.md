# Contract: MG-1217 options

| Option | Values | Rules |
|---|---|---|
| `--usage-file FILE` | path | CLI only; with `--usage-start`; required on a non-mock CLI run |
| `--usage-start PCT` | 0..100 | CLI only; >= 85 refused (exit 3, `cli.usage_stop`) |
| `--cell-time-cap S` | 30..3600 | CLI only; default `--timeout` |

Codes: `cli.usage_stop` (delta|ceiling), `cli.usage_unknown`. Exit 2 usage errors; 3 refusal before start.
