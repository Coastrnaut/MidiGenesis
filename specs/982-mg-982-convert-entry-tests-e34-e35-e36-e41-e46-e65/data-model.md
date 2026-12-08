# Data model: MG-982

As MG-981 data-model.md (entry fixture manifest `mg.r7.entry_fixtures/1`, recorded run folder, override file, case log
line, assertion map, fixture state), with these differences:

- `entry` is one of `E34`, `E35`, `E36`, `E41`, `E46`, `E65`.
- `files[].class`: `D`, `S`, `P` or `I` (never registered); E34 captures are `S` (built-in planted corpus), E65 sidecar
  copies `D`; no `I` row is expected.
- Recorded run folders follow the MG-949 run files per entry (E34 cases.jsonl; E35 per-class.json, counterexamples.json,
  coverage.json; E36 cases.json; E41 pairs.json; E46 bench-census-1.json, bench-census-2.json, cells.tsv; E65 briefs/,
  cells/, per-preset.json) and the `steps.json` additions of `contracts/entries-m8.md`.
- Override files (`fixtures/overrides/<case>.json`) may name only: E35 PER_TOOL, SEED; E36 SEEDS; E41 CASES, SEED; E46
  GRID, ITERATIONS, WARMUP; E65 SEED. Registered mode refuses any override (exit 7
  `entry.refused.overrides_registered`); the override is written into the result and manifest.
- Route-stage expected output: `{next: "continue"|"analyze", reason}`.
- Assertion map header: `subject:` names `mg_evidence entry analyze --entry Exx` (both stages; E65 also `entry step`),
  the runner and `residual_eNN.py`; `planted: <n>`; row kinds `exact`, `equivalent`, `unneeded`.
