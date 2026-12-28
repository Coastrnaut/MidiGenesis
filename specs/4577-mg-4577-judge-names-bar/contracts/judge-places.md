# Contract: places in the judge's result

```json
{"code": "factory.judge.clashes", "rule": "...", "verdict": "remark", "value": 9, "message": "(as today)",
 "kind": "bars", "at": [{"lane": "BASS", "lanes": ["BASS", "GTR"], "section": "Verse", "section_bar": 4, "song_bar": 12, "last_song_bar": 12}], "places": 9,
 "where": "bar 12 BASS and GTR, and 8 more"}
```

- The example shows one of the six written places. Fields of today keep name and value. (The writer sorts fields by name, so new ones stand between them.)
- `rules` stays `mg.factory.judge/1`, `constants_sha256` stays.
- A stored reason of a hold gets `where` only.
- `whole_song` has no `at` and no `places`.
- `chart_lines`: each entry of `at` has only `line`: `"kind": "chart_lines", "at": [{"line": 14}], "places": 1, "where": "chart line 14"`.
- `lane`, `section`, `section_bar`, `song_bar` and `places` mean the same as in the chart checks (ruling 301). `lane` is the first lane, `ALL` for a silence, and
  missing when no lane is meant.
- Beside `rules`: `"places_rules": "mg.factory.places/1"`. Without it, a record is proved again without places.
- `not_measured` and `not_applicable` in the read-back have no place, like a pass.
- Silence, notes in bars 1 and 4 only: `"where": "bars 2 to 3"`, `at` has `song_bar` 2 and `last_song_bar` 3.
- No request to an AI holds `kind`, `at`, `places`, `where` or `places_rules`.
