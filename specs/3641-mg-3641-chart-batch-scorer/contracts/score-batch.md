# Contract: batch scoring (MG-3641)

## `midigenesis suggest --score-batch BATCH.json --out REPORT.json [--midi-dir DIR] [--json]`

- A candidate may omit `midi`: it is compiled with O's MIDI credit, written to `DIR/<id>.mid` (`midi_path` in its row)
  and scored as if supplied; its id is then letters, digits, `-`, `_` or `.` (at most 64).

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
- Each `strict` carries `witness` (data-model.md): margins with comparator, boundary, signed slack, at_bound and the
  guard's own passes; five-state guard_status; binding_guards; first_unresolved_guard; an id over pins and limits.
- Decision 181: each pinned row carries `category` ("171-add-remove" or "171-none", lane note counts against O).
- Decision 146: each scored candidate carries `strict` {verdict, causes, rules_stamp, e1_flags, e1_registration},
  produced by accept.py's `verdict()` on {final: candidate, parent: O, original: O, no chain}; equal to single
  acceptance of that contract. Report field `analyze_starts`. Extra switches: `--revoked`, `--grandfathered`,
  `--e1-report-only`, `--hookmap`. Optional `title` (default "batch") and per-candidate `spans`.

## `python -I morph.py ... [--batch-score] [--emit-edits FILE]` (MG-3641, owner decision 175)

- `--seconds` up to 900 on the local CLI (default 90, 300 with `--deep`); the MCP/stdio tool keeps its maximum of 90.
- `--batch-score` also returns `coverage` {summary, receipt} (MG-3647), one record per setting; `--coverage-out FILE`
  writes the receipt.
- `--deep`: up to 200 settings (experiment.py's deep budget); `requested` 200; `--emit-edits` up to 200 items.
- `--batch-score`: new fields `scoring` ("batch"), `scorer_starts`, `shortlist`; each decision gains `e1` and
  `chart_v2`; `recommendation` is null and `decision` names the screen.
- `--emit-edits FILE`: JSON array of `{"morph":{"changes":[...]}}`, at most 50; report field `emitted_edits`.
- `--emit-charts DIR`: `DIR/NN.mgchart` and `DIR/NN.mid` per scored alternative; row field `emitted_chart`, report
  field `emitted_charts`.
