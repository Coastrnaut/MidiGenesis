# Data model: MG-854 (R6-278)

- Register (legacy shape from `sreg::loadRegister`): header keys, `sources[]` (id, category, title, ..., informs[]),
  `feature_map{MG-###: {sources[], rationale}}`, `excluded[]`.
- Record (source-register): (location, object with `kind` header|source|feature_map|excluded); location = line number
  (JSONL/legacy) or relative path (register folder).
- Finding: {severity ERROR|WARNING, rule, detail}; printed `<severity> <rule>: <detail>`.
- Protocol tree: index.json {schema, versions[{version, file, status draft|frozen, sha256, frozen_utc, frozen_by}]},
  preregistration-vN.json, prompts/{tuning,holdout}.json, human-evidence.json, human-study/status.json,
  docs/metrics/metric-registry.json.
- Planted case: folder name, input files, expected exit code and expected words.
- Parity case: {case, old{exit, defects, defects_digest}, new{...}}.
