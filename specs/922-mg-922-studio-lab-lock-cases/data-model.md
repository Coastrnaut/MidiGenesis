# Data model: MG-922

## Lock-case result (mg.lock_cases/1)
| field | type | notes |
|---|---|---|
| schema | string | `mg.lock_cases/1` |
| mode | string | `e06` or `e60` |
| source | string | `scripts/experiments/<mode>/analysis.py make_cases()` |
| count | integer | 990 (e06) or 120 (e60) |
| cases_sha256 | string | 64 hex, sha256 of the compact canonical dump of `cases` |
| cases | object | the make_cases() document |

E06 document: schema `midigenesis.r6.e06_cases.v1`, seed 20261203, sizes [{condition, locks, per_principal}], cases
[{case `E06-NNNN`, song `main-NN`, principal cli|mcp, condition, locks on|off, kind, rank 0..2^31-1, expected
commit|refuse}].
E60 document: schema `midigenesis.r6.e60_cases.v1`, seed 20261203, classes [control, stale_disjoint, stale_conflict],
cases [{case `<song>#NN`, workspace, class, note_rank 3*i}].

## Trace (mg.auto_trace/1, `result.trace` of `auto log --trace`)
| field | type | notes |
|---|---|---|
| schema | string | `mg.auto_trace/1` |
| budget | integer | 1..64, default 12 |
| evaluations[] | object | revision, note_share (number or null), note_failed[], failed[], plan_ok, objective [int, number], guard_flagged |
| trace[] | object | i (1-based), best_so_far (revision), share (number), stop_rule_fired (bool) |
| anytime_auc | number or null | mean of the trace shares |
| first_full | integer or null | first i with share 1.0 |
| stop_rule | string | rule D text |
| stop_at | integer or null | i where rule D fires |
| by_construction.plan_ok_at_first | bool or null | plan_ok of the first evaluation |

## Census (`result.census`)
| field | type | notes |
|---|---|---|
| runs[] | object | run, evaluations, label (null for this run; by_construction or contrast) |
| distinct_shares | number[] | sorted |
| seed_sensitive | bool | more than one distinct share |
