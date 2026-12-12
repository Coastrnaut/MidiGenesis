# Contract: `studio album links` (`mg.album.links/1`)

`studio album links --project P [--album TOKEN] --json`. Read-only, offline. Exit 0 for both outcomes; 7 `ws.album.none`
without an album; 2 `ws.album.token` for an unknown revision.

```json
{"outcome": "measured", "album": {"number": 3, "token": "a3-...", "hash": "...", "tracks": 3}, "order": ["one", "two"],
 "rate": 0.4, "chance": 0.03, "rate_over_chance": 0.37, "verdict": "above_chance",
 "links": {"schema": "mg.album.links/1", "figure": "...", "null_model": "...", "draws": 200, "seed": 20261212,
   "figures": 60, "linked": 24, "chance_low": 0.0, "chance_high": 0.1, "chance_figures_mean": 61.5,
   "songs": [{"song": "one", "measured": true, "figures": 20, "held_out": 0, "linked": 8}],
   "motifs": [{"name": "TUNE", "held_out": true}],
   "link_count": 8, "links": [{"steps": [[2, 0], [-1, 0], [3, 0], [1, 0]],
     "places": [{"song": "one", "track": 1, "track_name": "Pad", "voice": "top2", "bar": 1, "start": 0}]}]},
 "note": "..."}
```

- `not_measured`: `rate`, `chance`, `rate_over_chance` and `verdict` are null and `reason` is set.
- Songs without a version: `measured` false with a reason; numbers null.
- `verdict`: `above_chance` when rate > chance_high, `below_chance` when rate < chance_low, else `within_chance`.
- The numbers above show the shape only.
