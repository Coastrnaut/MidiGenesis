# Contract: `midigenesis target` (MG-3715)

```text
midigenesis target check V1 V4 --rules RULES.json [--genre G] [--dialect funk|industrial] [--plan PLAN.json]
    [--hook-check LOCKCHECK.json] [--json] [--out FILE.json]
midigenesis target score FILE --rules RULES.json [--genre G] [--dialect D] [--plan PLAN.json] [--json] [--out FILE.json]
```

- V1, V4, FILE: `.mgchart` (needs `--dialect`) or a MIDI file.
- Genre: `--genre`, else the chart's dialect name, else the rules file's genre; resolved through the file's aliases.
- Text output: `target check: PASS|FAIL CHART <v4> (threshold <t>; v1 <v1>; genre <g>)`, then one line per failed gate
  reason.
  `--json` prints the report; `--out` writes it (refused when the file exists).

Exit codes: 0 PASS; 5 FAIL; 2 usage; 3 input or rules error (`target.rules.invalid`,
`target.rules.genre_mismatch` (the genre is neither the file's nor one of its aliases), `target.output.exists`,
`target.input.unreadable`, `target.input.not_built`, `target.plan.invalid`,
`target.hook.invalid`).

Gate reasons, in report order: `chart.gate.range`, `chart.gate.parse`, `chart.gate.hook`, `chart.gate.gate_term`,
`chart.gate.note_count`, `chart.gate.register`, `chart.gate.chord_track`, `chart.gate.lanes`, `chart.gate.onset_shift`,
`chart.gate.fault_rise`, `chart.gate.velocity_only`. `gate_term` is parent-relative (check and `editGates`);
`target score` lists gate terms outside their band with status `reported` and never zeroes on them.

accept.py: `--target-rules RULES.json [--target-plan PLAN.json] [--target-hook-check LOCKCHECK.json]` runs
`target check O.source final.source --dialect <contract dialect> --rules ... --json` in `main()` after `accept()`; the
verdict gains `target_check`; FAIL adds the cause `target check FAIL: CHART <x> ...` and a strict pass becomes
`retained reference`; a run error makes the verdict `error`. Without `--target-rules` nothing changes.
