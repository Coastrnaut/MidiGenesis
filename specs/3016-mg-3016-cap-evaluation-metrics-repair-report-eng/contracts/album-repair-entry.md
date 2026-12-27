# Contract: an entry of `repairs` in `mg.auto.album_run/1` (additive)

```json
{"pass": 1, "track": "t2", "code": "auto.album.relation", "accepted": true, "reason": "accepted", "branch": "auto-album/run-1/t2/p1",
 "name": "a declared song-to-song key, tempo or seam relation fails (located to the seam)",
 "score_before": {"satisfied": 9, "faults": 1}, "score_after": {"satisfied": 10, "faults": 0},
 "score_difference": {"satisfied": 1, "faults": -1}, "kept": "after"}
```

Without a candidate (lock, nothing repairable): `score_before` only (and `name` when there is a code). The decision log's `album_repair` steps are unchanged. Readers treat absent keys in older results as not recorded.
