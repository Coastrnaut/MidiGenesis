# Contract: receipt `mg.evidence.f0b4-receipt/1`

Canonical JSON (sorted keys, no insignificant whitespace, final newline). Example shape (values illustrative):

```json
{
  "schema": "mg.evidence.f0b4-receipt/1",
  "label": "mock",
  "feature": "MG-1152",
  "run_utc": "2026-12-11T02:00:00Z",
  "ceiling_micro_usd": 1500000,
  "ceiling_source": "option",
  "price_table": {"sha256": "…", "date": "2026-12-10"},
  "study_binary": {"sha256": "…"},
  "census": {"sha256": "…", "study_binary_sha256": "…"},
  "domain": {"path": "docs/…/f0b4-domain.json", "sha256": "…", "blob": "…", "commit": "…",
             "commit_time": "2026-12-10T18:00:00-05:00", "denominator": 40,
             "scripts": [{"arm": "gen", "id": "g01", "path": "…", "blob": "…"}]},
  "arms": {
    "gen":   {"denominator": 40, "paths_run": 40, "ceiling_stops": 3, "stopped_ids": ["g07", "g19", "g33"],
              "done": 36, "other_ends": [{"id": "g12", "reason": "answer_invalid"}], "g1": "pass"},
    "pplus": {"denominator": 40, "paths_run": 40, "ceiling_stops": 4, "stopped_ids": ["…"],
              "done": 36, "other_ends": [], "g1": "pass"}
  },
  "g1": {"limit": 4, "rule": "ceiling_stops <= 4 of 40 in each arm separately", "verdict": "pass",
         "failing_arms": []},
  "scale_reference": [{"build": "…", "route": "…", "fields": {"…": 0}}],
  "spy_sends_total": 0
}
```

Rules:
- `paths_run` equals `denominator`; `ceiling_stops + done + len(other_ends) == paths_run`.
- `g1` of an arm is `pass` iff `ceiling_stops <= 4`; overall `verdict` is `pass` iff both arms pass; `failing_arms`
  lists `{arm, ceiling_stops}` sorted by arm.
- `scale_reference` is present only when the domain declares it; it holds only the declared fields, labelled by build
  and route, and no field of it is an input to `ceiling_micro_usd`.
- No absolute host path, user name, key material or provider name appears in the receipt.
- Two runs on the same inputs differ only in `run_utc`.
