# Contract: `workspace.open_project` names pad and bass repairs

New optional field of the answer, present only when at least one line was repaired:

```json
"pad_bass_repairs": [
  {"track": "Bass", "section": "A", "engine": "clave_son", "start_bar": 1, "bars": 8, "reasons": ["pad_bass.long_run bar 1 pitch 63"]}
]
```

- `start_bar` counts from 1. `left` is present only when something could not be repaired. The entries are those of `generator.apply`.
- Field description: "pad or bass lines of the plan that stayed on one pitch or one held note and were repaired, as for a new song; tell the
  person"; for `left`: "what could not be repaired".
- Input `guard_pad_bass` of `generator.apply`: its field description says "on for an opened plan file" where it said "off at first".
- Every other field, all tool descriptions and all errors are unchanged.
