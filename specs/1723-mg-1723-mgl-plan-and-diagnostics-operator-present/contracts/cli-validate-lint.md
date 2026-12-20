# Contract: `midigenesis mgl validate PLAN --lint` (text) and `mgl decompile` tempo

- Standard error: validation diagnostics, each problem once; a diagnostic repeated by a paired lint rule on the same line
  is left out.
- Standard output: lint findings, `skipped RULE: reason` lines, `flag:` lines, then exactly one last line
  `lint FILE errors=E warnings=W notes=N` (counts of the problem lines above, both streams).
- Exit codes: unchanged (4 parse, 5 validation or lint error, 6 generation, 0 otherwise).
- `--lint --json` and plain `validate`: unchanged.
- `mgl decompile`: `TEMPO` is the shortest decimal with at most 3 places that compiles back to the file's microseconds
  per quarter (112 BPM written as 535714 us prints `TEMPO 112`).
