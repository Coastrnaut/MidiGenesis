# Contract: `mg_evidence entry` for E58 (MG-944)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E58` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry E58 --run DIR --mode M --root DIR --stage plan` | `{missing[], accepted[], excluded[]}` or the not_estimable result | 0, 2, 3, 5, 7 |
| `entry analyze` | `... [--test-overrides FILE]` (stage full) | E58 result; writes drift-causes.json, constructs.json, funnel.json, variance.json | 0, 2, 3, 5, 7 |

Describe: GRAMMAR docs/mgl/grammar/mgl-1.grammar.json, N_SEEDS 5, CAUSES {a: [CADENCE], b: [ENERGY, DENSITY]},
NOT_TESTABLE {c, d} texts; none overridable; methods none; deviations: the three method notes verbatim.

Recorded calls: declared corpus calls; per accepted plan `snapshot --input P --seed S --out F --overwrite`; per engine
seed `metrics --mgl P --seeds s`, `snapshot ...`, `adherence --plan P --score F`. Keys: research.md U6.
