# Contract: matcher commands (MG-3676)

```
midigenesis events pair A.mid B.mid [--tolerance N] [--match identity|edit-2tick] [--json]
midigenesis events hook MIDI --map MAP.json --o-sha256 HEX [--json]
midigenesis events compare STEPS.tsv [--json]
```

- `pair`: default `--match edit-2tick` (today's output plus `matcher`, `groups`, ambiguous counts). `--tolerance N`
  keeps working as today with edit-2tick: the descriptor then records `tolerance_ticks` N and `tolerance_override`
  true, so a result made with another tolerance is never mistaken for edit-2tick v1. With identity it is refused
  (exit 2).
- `hook`: hook-legacy-ppq8 v1; output as data-model; map_mismatch when HEX differs from the map's o_midi_sha256.
- `compare`: old edit-2tick v1, new identity v1; exit 0 when read (changed steps listed), 2 usage or malformed TSV,
  3 unreadable steps file; a step whose files cannot be read is a failed row.
- Exit codes: 0 ok, 2 usage, 3 io, 4 parse (unreadable MIDI or map JSON).
- mg.edit.trace/1 `matcher`: mg.match/1 edit-2tick for chart-write/replace, `{"schema":"mg.edit.pair/1","mode":"index"}`
  for chart-morph (names agreed with slot-7's MG-3649 amendment / MG-3677).
- Review tools: accept.py silent, `changed`/171 and hook sections, coverage.py receipts and chart_review rows carry
  `matcher` (the descriptor of the rule they used). Numbers unchanged.
