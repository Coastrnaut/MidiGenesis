# Contract: `mg_evidence entry` for E57 (MG-936)

| command | arguments | exits |
|---|---|---|
| `entry describe --entry E57` | | 0, 2 |
| `entry step --entry E57 --step random-plans --run DIR [--root DIR] [--test-overrides FILE]` | writes steps/random-plans.json and the candidate plans | 0, 2, 3, 5, 7 |
| `entry analyze --entry E57 --run DIR [--root DIR] [--test-overrides FILE]` | writes realisations.json, comparisons.json, controls.json, x8.json, result.json | 0, 2, 3, 5, 7 |

Studio calls: per bindable cell `snapshot --input PLAN --seed S --out NNNNN.mid --overwrite`, then (ok)
`adherence --plan PLAN --score NNNNN.mid`; per (prompt, seed) unit and arm in STAND_INS order `lab arm --arm ARM
--prompt TEXT --prompt-id P --seed S --out ARM-P-S.mid --overwrite [--tempo-hint T] [--genre-hint G]` (hints for every
arm but P-text), then (exit 0) `adherence --plan neutral.mgl --score ARM-P-S.mid`; per random seed and attempt
`reproduce --mgl random-S-NNNN.mgl --seed S`, then (exit 0) `snapshot`, then (ok) `adherence --plan neutral.mgl`.
No provider call.

Optional keys (strict-reader rule, condition 10): filled at implementation from the emitter source, one row per key read: key | emitter src file:line | omission condition | old default kept. Every key not listed here is required (missing = exit 5, technical-failure record naming key and file).
