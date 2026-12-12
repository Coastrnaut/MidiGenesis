# Contract: stated genre (MG-1396)

| Form | Example |
|---|---|
| Text, top level, at most once | `GENRE POP` |
| JSON | `"genre": "pop"` |

- Unknown id: `mgl.sem.unknown_genre` at `/genre`, with the nearest id as hint. Repeated: `mgl.parse.duplicate_statement`.
- Record: song metadata `mgl.genre` = the id. Absent when the plan states none.

`midigenesis analyze FILE [--brief BRIEF.json]` adds, when a genre is stated or a brief is given:

```json
"genre": {"stated": "pop", "brief": "techno", "matchesBrief": false}
```

`stated` and `brief` are null when there is none; `matchesBrief` is null unless both are there. BRIEF.json is a composer
brief (`genre`) or a brief file with hints (`hints.genre`). An unreadable file is exit 3, a file that is no brief exit 4.
