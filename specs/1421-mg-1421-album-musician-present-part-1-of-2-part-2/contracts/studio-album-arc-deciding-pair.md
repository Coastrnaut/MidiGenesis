# Contract: `studio album arc --order-profile P --deciding-pair` (MG-1421 part 1)

Adds `result.deciding_pair` when a profile is given and at least one order was compared; otherwise the result is as
before. Without `--deciding-pair` the result is byte-identical to MG-702.

```json
"deciding_pair": {
  "chosen_order": ["t1", "t3", "t2"], "chosen_score": 0, "chosen_is_album": false,
  "next_order": ["t1", "t2", "t3"], "next_score": 1,
  "rule": "rise_fall", "pair": {"from": "t2", "to": "t3"},
  "statement": "the next best order (score 1) fails rise_fall at t2 -> t3; the chosen order (score 0) does not; advisory, the album is not re-ordered"
}
```

No next best order: `next_order`, `next_score`, `rule` and `pair` are null and the statement reads
"no other compared order scores differently (score S); no deciding pair".
