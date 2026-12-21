# Contract: semantic finding sentence (MG-2663)

`semantic[]` items of the `studio branch merge` report (and every other reader of `semanticFindingJson`) gain:

```json
{"kind": "parallel_fifths", "bar": 3, "beat": 1, "track_names": ["Bass", "Keys"],
 "text": "Parallel fifths between Bass and Keys at bar 3, beat 1."}
```

| kind | sentence start |
|---|---|
| parallel_fifths | Parallel fifths between |
| parallel_octaves | Parallel octaves between |
| register_collision | Register collision between |
| chord_fit_drop | Chord fit of <part> falls by <round((before-after)*100)>% |

Then " at bar <bar>, beat <beat>.". All other fields unchanged; exit codes unchanged (7 when refused).
