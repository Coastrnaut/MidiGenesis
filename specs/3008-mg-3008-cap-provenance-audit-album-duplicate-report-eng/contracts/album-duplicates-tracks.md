# Contract: `studio album duplicates`, the list of compared tracks

The result gains one required member. Everything else stays as in the contract of MG-746.

```json
{"outcome": "flagged",
 "album": {"token": "a4-...", "number": 4, "hash": "...", "tracks": 3},
 "order": ["t1", "t2", "t3"],
 "tracks": [{"id": "t1", "branch": "brn_...", "song_revision": "rev_..."},
            {"id": "t2", "branch": null, "song_revision": null}],
 "report": {"schema": "mg.album.duplicates/1"},
 "note": "..."}
```

A complete alert: `tracks` has one row per album track in album order; every track named in `report.pairs` has a version; `report.masked` lists the
exempted motif uses; every entry of `report.thresholds` and of a pair's `flags` states its status.
