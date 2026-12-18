# Contract: score audit record and command

`python -I score_audit.py SUGGEST.json [--midi REFERENCE.mid] [--lead-track NAME]` prints canonical JSON (spaced) and
exits 0 when `agrees` is true, 3 otherwise.

```
{ "schema": "mg.score.audit/1", "weights": "<profile>", "tolerance": 1e-12,
  "source_sha256": ..., "midi_sha256": ..., "sides": {"chart": Side, "midi": Side},
  "relation": Relation, "recomputed": {"values": {...}, "skipped": null|reason, ...},
  "differences": [Difference], "agrees": bool }
```

Decision functions: above_goal(score) is `score > 0.90`; strict_gain(after, before) is `after - before > 1e-9`.
