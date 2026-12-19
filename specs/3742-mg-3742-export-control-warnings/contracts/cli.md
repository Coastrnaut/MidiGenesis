# CLI contract: MG-3742

## midi-export (chart path)

`midigenesis midi-export FILE.mgchart --dialect funk|industrial --out F.mid [--credit TEXT] [--occurrences F.json ...] [--legacy-reader] [--strict-warnings]`

- Success: MIDI (and sidecar) written; standard output one line
  `midi-export: warnings=<W> unplayed_controls=<U>` plus ` (<code>=<n> ...)` when U > 0; exit 0.
- `--strict-warnings` and W > 0: nothing written; standard error
  `error: --strict-warnings: <W> warning(s), <U> unplayed authored control(s); nothing written`; exit 5.
- `--reader-check`: standard output unchanged (one JSON object); with `--strict-warnings` and W > 0: exit 5, no report.
- Other exit codes unchanged (2 usage, 3 read, 4 reader error, 5 no notes, 6 write).

## chart lint

`midigenesis chart lint FILE.mgchart --dialect funk|industrial [--json]`

- Text: `<code> line <N>: <message>` per finding, then `lint: unplayed_controls=<U>`.
- JSON: data-model.md lint report, one line.
- Exit 0 (U = 0), 5 (U > 0), 2 usage, 3 unreadable, 4 the chart cannot be read.
