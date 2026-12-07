# Contract: `mg_evidence entry` for E63 (MG-936)

| command | arguments | exits |
|---|---|---|
| `entry describe --entry E63` | | 0, 2 |
| `entry analyze --entry E63 --run DIR [--root DIR] [--test-overrides FILE]` | writes prompts.json, derangement.json, result.json | 0, 2, 3, 5, 7 |

Refusals as MG-935 (`recorded.*`, `entry.refused.overrides_registered`, `entry.refused.not_overridable`).

Studio calls per text-attributed prompt and seed: `lab arm --arm P-text --prompt TEXT --prompt-id ID --seed S --out
NNN-S.mid --overwrite`, then (exit 0) `adherence --plan neutral.mgl --score NNN-S.mid`; then for the E57 check (only
when enabled and E57 has a recorded result of record with the seed-2026 count) the same pair per tuning prompt at seed
2026 with `check-NNN.mid`.

Keys read: see data-model.md. Sealed briefs by id only in every file the analysis writes and in steps.json.

Optional keys (strict-reader rule, condition 10): filled at implementation from the emitter source, one row per key read: key | emitter src file:line | omission condition | old default kept. Every key not listed here is required (missing = exit 5, technical-failure record naming key and file).
