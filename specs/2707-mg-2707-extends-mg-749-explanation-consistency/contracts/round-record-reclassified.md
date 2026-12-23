# Contract: mg.critique.round/1 additions (MG-2707)

Optional, present only when at least one bar is reclassified:

```json
"reclassified_total": 2,
"reclassified": [
  {"metric": "...", "bar": 5, "value": 0.25, "reference_before": 0.40, "reference_after": 0.31,
   "flagged_before": false, "flagged_after": true,
   "explanation": "local value unchanged; the song reference moved from 0.4000 to 0.3100"}
]
```

- Order: metric, then bar; at most 64 entries.
- Readers treat a missing field as an empty list and total 0. Nothing else in the record changes.
