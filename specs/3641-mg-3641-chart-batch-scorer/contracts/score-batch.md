# Contract: batch scoring (MG-3641)

## `midigenesis suggest --score-batch BATCH.json --out REPORT.json [--json]`

- Accepts no other `suggest` option (exit 5, `--<name> is not accepted with --score-batch`) and no positional chart
  (exit 5); an option unknown to `suggest` is a usage error (exit 2, option table).
- Exit 0: report written (rows may be `error`). Exit 5: unreadable or invalid batch file, an O that cannot be scored, an
  `--out` equal to an input, or an unwritable report; nothing written.
- stdout: with `--json` one line `{"schema":"mg.suggest.score_batch/1","counts":{...}}`; else one summary line.
- Per candidate `suggest` equals `midigenesis suggest SOURCE --reference-midi MIDI --dialect D --weights W --lead L
  [--source-sha256 S --midi-sha256 M] --json` without `elapsed_seconds`; `analysis` equals the `result` of
  `midigenesis_studio_core studio chart analyze SOURCE --dialect D --weights W --lead-lane L --original O.source --json`.
- `e1.delta` = `suggest.chart.known["melody.interval_entropy"]` of the candidate minus that of O, or `"unknown"`.

## `python -I accept.py --batch BATCH.json --bin-dir DIR [--guard-first] [switches]`

- BATCH.json is the same `mg.suggest.score_batch.input/1` file; every source and midi must be `{path, sha256}`.
- Switches: `--keymap`, `--receipts`, `--setup`, `--studio`, `--silent-report-only`, `--register-report-only`,
  `--harmony-report-only`, `--pcset30-report-only`, `--bass-line-report-only`, `--legato-report-only`,
  `--held-ratio-report-only`, with the meaning they have in single acceptance.
- stdout: `mg.accept.batch/1` in canonical indent1 JSON. Exit 0 when the batch ran (whatever the per-candidate verdicts),
  2 for usage, 3 for an error that stopped the whole batch (verdict `error` with causes).
- Guard order for `refused_by`: RG7, HD1, pcset30, bass_line, legato, held_ratio, length, silent.
