# Contract: slot fields in the album file and in `studio album check`

Album file (part):

```json
{"id": "opener", "title": "First", "key": "D major", "tempo": 116, "energy": 0.8, "slot": "opener",
 "brightness": "bright", "metre": "4/4", "form_template": "song_aaba", "bars": 32, "motif": "SIGNAL", "transform": "inversion"}
```

`studio album create --file FILE` and `midigenesis_ws album set --file FILE` read it. A bad value is refused with
`ws.album.slot_field`; nothing is stored.

`studio album check --json` (part, only when a track states a field):

```json
"slot_fields": {"outcome": "fail", "note": "...", "tracks": [{"id": "opener", "fields": [
  {"field": "brightness", "outcome": "pass", "wanted": "bright", "found": "bright (mean pitch 66.4)", "reason": ""},
  {"field": "metre", "outcome": "fail", "wanted": "4/4", "found": "4/4, 3/4", "reason": ""},
  {"field": "motif", "outcome": "not_measured", "wanted": "SIGNAL", "found": "", "reason": "no song version"}]}]}
```

A `fail` here makes the check's `outcome` `fail`. `not_measured` does not. Exit codes are those of `studio album check`.
