# Data model: Evidence C05-R3

Base schema: `specs/rp-001-evidence-round2/data-model.md`. Additions:

- **Merged link (Ferdowsi et al.)**: all candidate fields, `revision: 3`, `merged_from: "scout-hci"`, `directness:
  "indirect"`.
- **Merged contrary (EvalGen)**: candidate contrary fields (work_key, title, locator, finding, bearing, cache fields),
  `revision: 3`, `merged_from: "scout-hci"`.
- **Merged contrary (tau-bench)**: candidate fields incl. `rebuttal_hint`, `target_reason`, `revision: 3`,
  `merged_from: "scout-contra"`.
- **no_direct_search**: list of query objects mirrored in `search-log-C05.jsonl` (>= 6, >= 2 sources).
- **Screening rows**: 4 rows with claim_reason C05-R3 (Cococo: exclude, preference approval not invalidity rejection).

State: candidate → verified → merged (unreviewed) | dropped (logged).
