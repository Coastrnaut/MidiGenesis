# Contract: `midigenesis target` (MG-3715)

```text
midigenesis target check V1 V4 --g-rules G.json [--f-rules F.json] [--dialect funk|industrial]
    [--plan PLAN.json] [--located CELLS.json] [--hook-check LOCKCHECK.json]
    [--chart-v1 X --chart-v4 Y] [--json] [--out FILE.json]
midigenesis target score FILE --g-rules G.json [--f-rules F.json] [--dialect D] [--plan PLAN.json] [--json] [--out FILE]
```

- V1, V4, FILE: `.mgchart` (needs `--dialect`) or a MIDI file (`.mid`, `.midi`).
- `--chart-v1` and `--chart-v4` go together (both or neither).
- Text output: one line `target check: PASS|FAIL composite <v4> (threshold <t>)`, then one line per failing code.
  `--json` prints the report; `--out` writes it (refused when the file exists).

Exit codes: 0 PASS (score: written); 5 FAIL; 2 usage; 3 input or rules error (`target.rules.invalid`,
`target.input.unreadable`, `target.input.not_built`).

Refusal codes, in report order: `target.term_unknown`, `target.below_threshold`, `target.term_drop`,
`target.guard.unlocated_edits`, `target.guard.chord_track`, `target.guard.lanes`, `target.guard.register`,
`target.guard.note_count`, `target.guard.onset_shift`, `target.guard.chart_floor` | `target.guard.chart_floor_missing`,
`target.guard.fault_rise`, `target.guard.range`, `target.guard.parse`.

accept.py: `--target-rules G.json [--target-fault-rules F.json] [--target-plan PLAN.json]` runs
`target check O.source final.source --dialect <contract dialect> --chart-v1 <O chart> --chart-v4 <final chart> --json`;
the verdict gains `target_check` (the report); FAIL adds the cause `target check FAIL: <codes>` and a strict pass becomes
`retained reference`. Without `--target-rules` nothing changes.
