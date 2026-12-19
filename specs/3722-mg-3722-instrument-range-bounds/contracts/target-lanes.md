# Contract: `midigenesis target lanes`

```
midigenesis target lanes FILE --rules RULES.json [--dialect funk|industrial] [--json]
```

- Reads FILE (.mgchart needs --dialect, else MIDI) and the rules file (lane overrides only). Writes nothing.
- Text: one line per non-drum lane: `NAME program P role R family F LO..HI|open notes N out O margin M [agrees|disagrees]`.
- JSON (`mg.target.lanes/1`): `{schema, input: {kind, sha256}, lanes: [LaneReport...]}` (data-model.md).
- Exit 0; 2 usage; 3 input or rules error (codes as `target score`).

# Contract change: range faults of `target check` / `target score`

- Bounds per spec FR-002 (program table); detail gains the role diagnostic for margins above 12 semitones.
- Schema ids unchanged (`mg.target.check/1`, `mg.target.score/1`).
