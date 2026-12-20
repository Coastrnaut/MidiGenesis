# Contract: `midigenesis tension-rank` (MG-1439)

```text
midigenesis tension-rank --curve V1,V2,...,Vn FILE.mid|FILE.mgproj [FILE...]
```

Exit 0 with JSON on stdout; 2 usage (no or bad curve: empty, non-number, outside 0..1, more than 512 values; no
candidate or more than 32; unknown option); 3 unreadable file; 4 invalid file. Offline and read-only.

```json
{"schema": "midigenesis.tension_rank/1",
 "curve": [0.1, 0.3, 0.6, 0.9],
 "candidates": [
   {"file": "rising.mgproj", "rank": 1, "distance": 0.0812, "bars_used": 4, "bars_unmeasured": 0,
    "tension": [0.12, 0.35, null, 0.88],
    "tension_density_correlation": {"value": 0.41, "label": "not a quality measure"}},
   {"file": "empty.mid", "rank": null, "reason": "no bar of the curve has pitched notes", ...}],
 "pooled_tension_density_correlation": {"value": 0.37, "label": "not a quality measure"},
 "note": "Ranked by the mean absolute distance between each candidate's per-bar tonal tension (MG-262) and the drawn curve, closest first. A distance to a drawn curve, not a judgement of quality; the ranking claims no musical improvement."}
```

Numbers are rounded to 4 decimals; an undefined correlation has `"value": null` and `"reason"`.
