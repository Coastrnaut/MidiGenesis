# Data Model: MG-2084

## Status records document (read only)

| Field | Type | Rule |
|---|---|---|
| `entries` | array | required; each item an object |
| `entries[].id` | string | required (`Exx`) |
| `entries[].status` | string or null | `not_run` + reason `holdout_sealed` = sealed |
| `entries[].reason` | string or null | see above |
| `entries[].provider_spend_usd` | number, optional | > 0 = paid; a non-number is malformed |

Other fields (the results registry's `outcome`, `estimate` and so on) are ignored. A later record for the same id
replaces an earlier one only if both are identical; two different records for one id are malformed.

## Classification

- sealed(id): record exists, `status == "not_run"`, `reason == "holdout_sealed"`.
- paid(id): record exists, `provider_spend_usd` is a number > 0.
- Closure (run-all): `--only` entry and its transitive `depends_on` in the run's registry, else every entry; listed in
  registry order.

## Refusal

| Case | Exit | Code |
|---|---|---|
| closure holds a sealed entry | 7 | `evidence.refused.sealed` |
| else closure holds a paid entry | 7 | `evidence.refused.paid` |
| named records file unreadable or malformed | 3 | `evidence.io.status_records` |

Message: `refused: closure holds sealed entries [E..] and paid entries [E..]; unsealing is an owner decision`.
