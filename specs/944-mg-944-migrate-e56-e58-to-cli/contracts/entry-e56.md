# Contract: `mg_evidence entry` for E56 (MG-944)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E56` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry E56 --run DIR --mode M --root DIR --stage plan` | `{stop: null, cells[{id, prompt, plan_file, seed, brief_text}], a4[{id, song, seed}]}`, or `{stop: <not_estimable result>, check: [...]}` when steps.json `missing` lists absent sources | 0, 2, 3, 5, 7 |
| `entry analyze` | `... [--test-overrides FILE]` (stage full) | E56 result; writes cells.json, arms.json, x8.json; envelope exclusions, technical_failures | 0, 2, 3, 5, 7 |

Describe: FIELDS [tempo, key, metre], PAIRINGS [[claude-tools, claude-direct-mgl], [local-llm-tools, local-llm]],
X8_SEED 2026, X8_ACCEPTED {claude-direct-mgl: [28, 2], claude-tools: [30, 0]}; none overridable; methods
hodges_lehmann, percentile_bootstrap; TUNING_SIDECAR and LLM_ARMS listed (corpus.py values); deviations: the three method notes verbatim.

Recorded calls (as implemented 2026-12-07): steps.json `missing` from corpus.missing_local_sources (census names only the
first absent path, so no census call is made); when none is absent the declared studio command `corpus read --root R
--kind cell` (src/cli/studio_corpus.cpp); per cell `snapshot --input P --seed S --out F
--overwrite`, `adherence --plan P --brief B --score F`; per A4 cell `lab critique-loop --song P --compile-seed S --seed S
--mode a1`. Keys: research.md U6.
Snapshot `written` is read under `result.output`, the real envelope seen in the D run.
