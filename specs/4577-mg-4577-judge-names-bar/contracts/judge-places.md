# Contract: places in the judge's result

```json
{"code": "factory.judge.clashes", "rule": "...", "verdict": "remark", "value": 9, "message": "(as today)",
 "kind": "bars", "places": [{"first": 12, "last": 12, "lanes": ["BASS", "GTR"]}], "places_total": 9,
 "where": "bar 12 BASS and GTR, and 8 more"}
```

- The example shows one of the six written places. Fields of today keep name and value. (The writer sorts fields by name, so new ones stand between them.)
- `rules` stays `mg.factory.judge/1`, `constants_sha256` stays.
- A stored reason of a hold gets `where` only.
- `whole_song` has no `places` and no `places_total`.
- Beside `rules`: `"places_rules": "mg.factory.places/1"`. Without it, a record is proved again without places.
- `not_measured` and `not_applicable` in the read-back have no place, like a pass.
- Silence, notes in bars 1 and 4 only: `"where": "bars 2 to 3"`, `places` has first 2 and last 3.
- No request to an AI holds `kind`, `places`, `places_total`, `where` or `places_rules`.
