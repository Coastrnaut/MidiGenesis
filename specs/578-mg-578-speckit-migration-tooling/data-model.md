# Data model: MG-578 migration audit

All entities are read-only inputs; the audit produces only a report.

| Entity | Source | Key fields used | Rules |
|---|---|---|---|
| Ledger record | `.autonomy/ledger.json` `features[]` | id, name, phase, predecessors, slug, spec_path, scope, acceptance (identity); state, evidence, checks (progress) | IDs MG-001..MG-581, unique, ordered |
| Baseline ledger | git `2aa68f9` | `features[]` (301) | reference for MG-001..MG-301 |
| Activation ledger | git `de63700` | `features[]` (581) | MG-302..MG-581 must equal the current manifest, except documented wording edits |
| Append manifest | `docs/round3/ledger-append.json` | format, baseline_commit, historical_count=301, new_count=280, cumulative_count=581, features[] (280) | all pending, evidence and checks empty; equals activation except documented wording edits (`WORDING_EDITS`) |
| Plan entry | `docs/archive/autocreator-round1.md`, `docs/archive/autocreator-round2.md`, `autocreator.md` | `#### MG-NNN — Name`, phase heading, `**Dependency:** ... **Spec slug:** ... **Scope:** ... **Acceptance:** ...` | round1 = 001..136, round2 = 137..301, active = 302..581 |
| Report | audit output | problems[] (`FAIL:`), allowed[] (`allowed:`), info[] | exit 0 iff problems empty |

## Historical record comparison (MG-001..MG-301)

```text
equal canonical JSON                          -> unchanged
identity field differs                        -> FAIL (always)
state reset (pass -> other; blocked/failed -> pending/in_progress) -> FAIL (always, MG-301 too)
id == MG-301                                  -> allowed (reported)
state changed AND evidence = baseline + >=1 new -> allowed (reported)
otherwise                                     -> FAIL (tampered)
```

Canonical JSON: `json.dumps(record, sort_keys=True, separators=(",", ":"), ensure_ascii=False)`.
