# Data model: MG-613

## Traceability row (design note, section "Traceability matrix")

| Field | Rule |
|---|---|
| Feature | `MG-NNN`, one row per ID in MG-612..MG-643, unique |
| Decision | non-empty text |
| Evidence | one or more items separated by `;` or `,`: `S####` registered in sources.json, or a backticked repository path that exists (under `docs/lab/`, `docs/round4/`, `docs/round5/`, `docs/`, `.autonomy/evidence/`); at least one item is a `docs/lab/` path or a source ID |
| Claim | non-empty: what the evidence shows |
| Limit | non-empty: what it does not show |
| Test | non-empty: how the owning feature demonstrates the decision |

## Lab document index (section "Lab evidence index")

Table rows `| path | what it measured | limits |`; every path exists under `docs/lab/`; at least 10 rows.

## Registered source (sources.json)

Existing schema (`research_check.py REQUIRED`) plus `method`, `design_hypothesis`, `alternatives`, `test`, `informs`.
New IDs S1100..S1149; `informs` holds Round 5 IDs; `feature_map[MG-NNN].sources` lists every new source informing it.

## Validation states

valid (exit 0, summary line) | violations (exit 1, one `ERROR <rule>: ...` per defect) | unreadable (exit 2).
