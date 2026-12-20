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

## Sealed list (read only; research ruling 2026-12-20)

| Field | Type | Rule |
|---|---|---|
| `schema` | string | must be `mg.evidence.sealed_entries/1` |
| `reason` | string | must be `holdout_sealed` |
| `ids` | array of non-empty strings | every listed id is sealed (committed file: `E43`, `E63`) |
| `date`, `source` | string | informational; no paths, hashes or custody details |

Default `docs/lab/engineering/rounds/round6/results/sealed-entries-2026-12-20.json` under `--root`; `--sealed-list FILE`
names another. Missing, unreadable or malformed: the guarded run refuses (fails closed).

## Classification

- sealed(id): id is in the sealed list, or its record exists with `status == "not_run"`, `reason == "holdout_sealed"`.
- paid(id): record exists, `provider_spend_usd` is a number > 0.
- Closure (run-all): `--only` entry and its transitive `depends_on` in the run's registry, else every entry; listed in
  registry order.

## Refusal

| Case | Exit | Code |
|---|---|---|
| closure holds a sealed entry | 7 | `evidence.refused.sealed` |
| else closure holds a paid entry | 7 | `evidence.refused.paid` |
| named records file unreadable or malformed | 3 | `evidence.io.status_records` |
| sealed list missing, unreadable or malformed | 7 | `evidence.refused.sealed_list` |

Message: `refused: closure holds sealed entries [E..] and paid entries [E..]; unsealing is an owner decision`.
