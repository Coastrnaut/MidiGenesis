# Contract: the MIDI export report (MG-830)

## CLI text (standard error; nothing when the report is empty)

```text
export_report: <target> items=<rewrites + key approximations>
midi_rewritten: <one per rewrite, SmfExportReport::describe() text, the bundle's midi_rewritten text>
midi_key_approximated: <one per key approximation, the bundle's export_report.json detail text>
export_drop: key_change=<n>            (only when n > 0)
export_drop: same_pitch_overlap=<n>    (only when n > 0)
```

Order: rewrites in track then note order, key approximations in conductor order (song key, then key changes), counts in
kind-name order. `<target>`: the `--out` file name for single files; `<name>.mid` for midi-export; `NN-slug.mid` for
album export (one block per file). Printed after the file is in place; never on a refused or failed export.

Paths: `midigenesis_ws export --format mid`, `midigenesis generate --out`, `midigenesis midi-export`,
`midigenesis mgl compile --out`, `midigenesis_ws album export`.

## JSON (`midigenesis_ws export --json` in mid format; MCP `export.midi` and `song.export` result)

```json
"export_report": {"lines": ["midi_rewritten: ...", "midi_key_approximated: ...", "export_drop: key_change=1", "export_drop: same_pitch_overlap=1"],
                  "rewrites": 1, "key_approximations": 1}
```

`lines` equals the CLI lines without the header. Always present in these results (empty `lines`, zero counts when
nothing changed). MCP output schema: `{"type":"object","required":["lines","rewrites","key_approximations"],
"properties":{"lines":{"type":"array","items":{"type":"string"}},"rewrites":{"type":"integer","minimum":0},
"key_approximations":{"type":"integer","minimum":0}}}`, required in both tools.

## Exit codes
Unchanged (R6-061 table; no new code). A report is information, never a failure.
