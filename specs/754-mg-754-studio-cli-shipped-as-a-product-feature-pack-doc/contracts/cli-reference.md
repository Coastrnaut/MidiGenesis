# Contract: evidence.py cli-reference (MG-754)

```text
python -I scripts/experiments/evidence.py cli-reference write         --program <midigenesis_ws> [--root DIR]
python -I scripts/experiments/evidence.py cli-reference check         --program <midigenesis_ws|none> [--root DIR]
python -I scripts/experiments/evidence.py cli-reference deterministic --program <midigenesis_ws|none> [--root DIR]
```

- `write`: render and write docs/lab/engineering/rounds/round6/evidence-release/cli.md (LF, UTF-8).
- `check`: used commands vs the committed reference (undocumented, unknown); reference headings vs the command table
  (not_in_table, and missing: table commands absent from the reference); the planted entry must be caught (plant_missed).
  Prints the check result JSON and the closing line `r6_cli_reference_complete: OK commands=N used=U catalog_driven=C`
  only with 0 defects; otherwise `FAIL <kind> <detail>` lines and `r6_cli_reference_complete: FAILED`.
- `deterministic`: two renders byte-equal and equal to the committed file (read with CRLF turned into LF); closing line
  `r6_cli_reference_deterministic: OK bytes=B sha256=H`; `skip: ...` plus the OK line when the program is absent.
- Exit codes (R6-061 classes, as every evidence.py command): 0 the command did its job and states its verdict in the
  JSON `outcome` (`complete` or `defects`; a found defect is a verdict, never an exit code), 2 usage, 3 io (program or
  file missing or unreadable), 5 validation (the help answer is not a catalog). CTest passes only on the OK line,
  which is printed only with 0 defects.
- Offline: one child process (`studio --help --json`), no shell, no provider, 0 USD.

CTest (tests/r6/cli_reference/cli_reference.cmake): `governance.r6_cli_reference_complete` (check) and
`governance.r6_cli_reference_deterministic` (deterministic), LABELS governance, PASS_REGULAR_EXPRESSION on the OK line,
TIMEOUT 300; program `$<TARGET_FILE:midigenesis_ws>` when that target exists, otherwise `none`.
