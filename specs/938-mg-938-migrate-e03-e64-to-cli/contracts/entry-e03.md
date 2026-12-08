# Contract: E03 entry (MG-938)

## Commands

- `mg_evidence entry describe --entry E03` -> exit 0, stdout canonical JSON `mg.entry.describe/1` with the constants
  of data-model.md and `overridable: [SONGS, SEEDS, PARAMS, CROSS]`.
- `mg_evidence entry analyze --entry E03 --run DIR [--test-overrides FILE]` -> exit 0 after writing DIR/per-song.json
  (when the grid ran) and printing the result object (the runner writes result.json as today); exit 7
  `entry.refused.overrides_registered` with overrides in a registered run; a recorded-input refusal gives the
  technical-failure record with the MG-909 reason.

## Expected call plan (old calls plus declared)

Old (argv, order, count unchanged): `--help` (catalog), per song x param x level x seed `export --input
<..>/plan.mgl --format mid --out <..>/s<seed> --seed <seed>`, then per song the 3 x 3 cross exports.
Declared: before the first export of a (param, level) or cross cell one `plan set`; after each observed export one
`smf dump --input <..>/song.mid --notes`.

## Studio keys read (condition 9)

- catalog: `result.commands[].id`.
- plan set: `result.probe_track`, `result.sha256`.
- export: exit code and envelope presence only (the file check stays in the step list as `status` in steps.json).
- smf dump: `result.ppq`, `result.tracks[].name`, `result.notes`, `result.input.sha256`.

## Optional keys (FR-018, condition 10)

- plan set `result.probe_track` is required (null emitted when no probe is added). Optional keys, if any, are added with
  their emitter citation by task T029.
