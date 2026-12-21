# Contract: repair comparison in the study record

`result.json`, `fsd.windows[]`, added by MG-3818:

```json
{"checks": [{"outcome": "quarantined", "issues": ["..."], "base_revision": "<64 hex>"}],
 "repairs": [{"from_check": 0, "to_check": 1, "base_revision_kept": true, "issues_cut": false,
              "unchanged": [{"kind": "added note", "number": 0}],
              "changed": [{"kind": "added note", "number": 1, "fields": ["pitch"]}],
              "removed": []}]}
```

- `repairs` is an empty list when no readable answer followed a rejected readable one.
- Field names: `track`, `start`, `duration`, `pitch`, `velocity` (for a changed-note entry only the fields it can set).
- Only the study record has it; a run without the study options keeps its result.
