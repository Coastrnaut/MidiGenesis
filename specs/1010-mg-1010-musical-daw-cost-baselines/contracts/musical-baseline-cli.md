# Contract: `mg_repo_check musical-baseline`

```
mg_repo_check musical-baseline --cases FILE --dumps DIR [--identity FILE] --out DIR
mg_repo_check musical-baseline --self-test
```
- Reads `DIR/<case>.json` (oracle dump) for each case; a missing dump → row `failed (no dump: generation or reading failed)`; an unparsable dump → `failed (unreadable dump)`.
- `--identity` file: first line version JSON, second line binary SHA-256 (copied into the record header); absent →
  `unknown`.
- Writes `OUT/musical_baseline.tsv`.
- Stdout: `musical baseline: OK cases=N measured=M` or `musical baseline: DEFECTS n` plus `DEFECT <case> <why>` lines.
- Exit: 0 all measured; 1 any failed case; 2 input error (missing/duplicate case table rows, unsupported mode, bad
  tempo, missing option).
- Self-test: `musical-baseline self-test: OK (N cases)`.

# Contract: `tests/governance/r8/musical_baseline.cmake`
```
cmake -DMODE=record|test -DCLI=<midigenesis> -DORACLE=<mg_oracle_smf> -DREPO_CHECK=<mg_repo_check>
      -DSOURCE=<repo root> -DOUT=<dir> -P musical_baseline.cmake
```
- record: generate the five cases offline, dump, measure; prints the check's summary.
- test: record twice and compare byte identity; verify status.tsv rows and the no-score/listener-scope lines; no
  absolute path in the record. Ends with `r8_musical_baseline: OK ...` or FATAL_ERROR.
