# Contract: `mg_evidence entry` for E56 (MG-944)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E56` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry E56 --run DIR --mode M --root DIR --stage plan` | `{missing[], cells[], a4[]}` or the not_estimable result for absent sources | 0, 2, 3, 5, 7 |
| `entry analyze` | `... [--test-overrides FILE]` (stage full) | E56 result; writes cells.json, arms.json, x8.json; envelope exclusions, technical_failures | 0, 2, 3, 5, 7 |

Describe: FIELDS [tempo, key, metre], PAIRINGS [[claude-tools, claude-direct-mgl], [local-llm-tools, local-llm]],
X8_SEED 2026, X8_ACCEPTED {claude-direct-mgl: [28, 2], claude-tools: [30, 0]}; none overridable; methods
hodges_lehmann, percentile_bootstrap; deviations: the three method notes verbatim.

Recorded calls: declared `corpus census`, `corpus read --kind cell`; per cell `snapshot --input P --seed S --out F
--overwrite`, `adherence --plan P --brief B --score F`; per A4 cell `lab critique-loop --song P --compile-seed S --seed S
--mode a1`. Keys: research.md U6.
