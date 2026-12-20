# Contract: style profile (MG-1440)

```text
midigenesis style-profile --from DIR --declare-own-files --out PROFILE.json
midigenesis generate --style-profile PROFILE.json [other generate options] --out FILE.mid
```

`style-profile` exits 0 and prints `style profile: N files -> PROFILE.json`; 2 usage (missing `--declare-own-files`,
`--from` or `--out`; checked before any file is read); 3 unreadable folder or file; 4 invalid MIDI file; 5 no MIDI file
or more than 500. Nothing is written unless every file was read.

`generate --style-profile`: tempo and key come from `defaults` when `--tempo` / `--key` are absent; prints
`style profile: tempo 100, key E:major (from PROFILE.json)` (only the parts taken). A file that is not
`midigenesis.style_profile/1` or lacks the declaration: exit 5.

```json
{"schema": "midigenesis.style_profile/1",
 "declaration": "The person declared that they own these files or may use them (not verified).",
 "sources": [{"file": "a.mid", "sha256": "..."}],
 "defaults": {"tempo_min": 90, "tempo_max": 110, "tempo": 100, "key": "E:major", "notes_per_bar": 3.0, "programs": [0, 33]},
 "method": "..."}
```
