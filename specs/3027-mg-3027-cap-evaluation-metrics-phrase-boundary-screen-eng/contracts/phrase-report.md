# Contract: `phrases` in `midigenesis analyze` (schema mg.phrase_boundaries/1)

Shown in the normal analyze output only; absent from `analyze --all` (unchanged bytes). With no melody it is still shown: source none, note "no melody", empty `phrases`, boundaries with join `none` (song_end for the last).

```json
"phrases": {"schema": "mg.phrase_boundaries/1", "source": "lead",
  "phrases": [{"index": 1, "start": "1:1", "end": "3:1", "quarters": 8, "notes": 7},
              {"index": 2, "start": "3:2", "end": "5:3", "quarters": 9, "rest_before": 1, "notes": 8}],
  "boundaries": [{"section": "A", "bar": 5, "kind": "PAC", "label": "closing", "reason": "", "cadence": true, "join": "no_rest", "phrase": 2},
                 {"section": "B", "bar": 9, "kind": "PAC", "label": "closing", "reason": "", "cadence": true, "join": "song_end"}]}
```

Rules: phrases as the phrase-length metric splits them; `quarters` equals that metric's phrase length; `join` = rest when the first melody onset at or after the boundary starts a phrase, no_rest otherwise, song_end for the last section. Read-only; no metric changes.
