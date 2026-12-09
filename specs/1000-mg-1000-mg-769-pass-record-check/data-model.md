# Data model: MG-1000

## MG-769 pass record (read only)
- Ledger feature `MG-769`: `state` (pass|pending|blocked|...), `source_revision` (40 hex or null), `evidence` (list),
  `spec_path`.
- `<spec_path>/tasks.md`: lines `- [X] T0NN ...` for T015..T023; ticked = `[x]` or `[X]`.
- Committed records: `docs/lab/engineering/rounds/round6/evidence-build.json`, `.../freeze-env.json`.
- Rules: pass requires all nine tasks ticked, revision, non-empty evidence, both records tracked. Exactly one ledger
  record has id MG-769.

## Authority matrix (`tests/governance/r8/authority.json`)
```json
{
  "schema": "mg.r8.authority/1",
  "x06_closed": false,
  "x06_record": "",
  "pm_signoff": "",
  "mg769_successor": "",
  "rules": [
    {"id": "OD-R8-4", "source": "docs/lab/engineering/rounds/round8/round8-master-plan.md#1.1 @ round8/refactor",
     "date": "2026-12-09", "scope": "all", "status": "approved", "effect": "..."}
  ]
}
```
- `scope` in {rc1, isolated-round8, after-x06, all} for approved rows; `none` for not-mapped rows.
- `status` in {approved, not-mapped}. Not-mapped rows: empty effect, scope none.
- `id` unique, non-empty; `source` non-empty; `date` YYYY-MM-DD.
- `x06_closed: true` requires non-empty `x06_record`. `mg769_successor` empty or `MG-NNNN` present in the ledger and
  different from MG-769.

## Phase evaluation
| scope | before-x06 | after-x06 |
|---|---|---|
| rc1 | applies | closed |
| isolated-round8 | applies | applies |
| after-x06 | not yet | applies |
| all | applies | applies |
| none (not mapped) | not mapped | not mapped |
