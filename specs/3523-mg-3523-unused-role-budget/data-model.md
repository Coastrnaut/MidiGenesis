# Data model: MG-3523

## Role share (per job and limited dimension)

| Field | Meaning |
|---|---|
| key | the job's plan key (unique in the batch) |
| role | the job's role name (report only) |
| first | first share: floor(limit / jobs), +1 for the first (limit mod jobs) jobs in plan order |
| used | calls granted, or tokens settled |
| open | tokens reserved and not settled (tokens only) |
| moved_in | units received from jobs that ended |
| moved_out | units given away when this job ended |
| final | first + moved_in - moved_out |
| ended | true once the job's work returned |
| stranded | rest of this job that had no job left to receive it (kept in `final`, never used) |

Rules: sum of `final` over jobs = limit (the units of an ended job with no job left to receive them stay in its `final`
and are reported as `stranded`). A job may reserve while `used + open + want <= final` (tokens) or `used + 1 <= final`
(calls) and it has not ended.

## Share block (`role_shares` of the batch report)

```json
{
  "schema": "mg.role_shares/1",
  "order": ["k1", "k2", "k3"],
  "end_order": ["k1", "k3", "k2"],
  "rule": "first share = limit / jobs rounded down, the remainder one each to the first jobs in plan order; when a job ends, its rest (share - used - open) is split evenly among the jobs not yet ended, the remainder one each in plan order; ended jobs receive nothing",
  "dimensions": {
    "calls":  {"limit": 10,   "jobs": [{"key": "k1", "role": "melody_specialist", "first": 4, "used": 1, "moved_in": 0, "moved_out": 3, "final": 1, "stranded": 0}]},
    "tokens": {"limit": 1000, "jobs": [ ... ]}
  }
}
```

A dimension with limit 0 (unlimited) is absent.
