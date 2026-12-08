# Contract: `mg_evidence entry` for E50 (MG-943)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E50` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry E50 --run DIR --mode M --root DIR --stage seed --code C` | `{seedable, reason, files[]}` (writes items/<code>--*.mgl) | 0, 2, 3, 5, 7 |
| `entry analyze` | `... --stage reachable --code C` | `{reachable}` | 0, 2, 3, 5, 7 |
| `entry analyze` | `... [--test-overrides FILE]` (stage full) | E50 result; writes items.json, per-code.json, raw.json; envelope exclusions, technical_failures, cluster_bootstraps | 0, 2, 3, 5, 7 |

Describe: ARMS [[A, code], [B, locator], [C, hint], [D, fix]], MIN_CODES 25, MAX_CODES null (overridable), ALPHA 0.05,
MDE 0.51, RESAMPLES 10000 (overridable), SONGS, TAXONOMY, REPAIRER, COMMANDS; methods cluster_mean_t,
cluster_bootstrap_ci, exact_mcnemar, sign_test, holm (Holm runs in R6-090); deviations: the four method notes verbatim.

Recorded calls: `--help`; `mgl diagnostics --list`; `mgl diagnostics --explain C`; `mgl validate --mgl F --fixes`;
`mgl repair --mgl F --provider mock --info code|locator|hint|fix`. Keys: research.md S7.
