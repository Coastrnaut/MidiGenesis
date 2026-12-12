# Contract: `mg_repo_check test-census`

```
mg_repo_check test-census --revision SHA --list CONFIG=PLATFORM=FILE [--list ...] --out DIR
                          [--timing CONFIG=FILE ...] [--previous CENSUS.tsv] [--inventory-root REL ...]
                          [--source-root DIR] [--build-root DIR]
mg_repo_check test-census --self-test
```

Exit codes: 0 census written, no defect; 1 census written with defects (duplicate name, duplicate label, disposition
without reviewer, missing second reviewer); 2 input error (missing argument, unreadable or non-json-v1 listing,
unknown platform, unknown timing format, unknown previous header, root outside the checkout). Defect lines:
`DEFECT <file>:<line> <text>`. Last stdout line: `test census: OK rows=N configs=C` on exit 0.

Self-test: prints `test-census self-test: OK (<n> cases)` on success (tools/repo_check/main.cpp convention). The planted cases also run inside `mg_repo_check self-test` (CTest `governance.r6_repo_check_helpers`), so they stay fast (no large fixtures) and create files only in TempTree folders.

CTest registrations (tests/repo_check/batches/r8-g2.cmake):
- `governance.r8_test_census_selftest`: `test-census --self-test`.
- `governance.r8_test_census`: driver `tests/governance/r8/test_census.cmake` writes the build's own listing with
  `ctest --show-only=json-v1` (no test executed), runs the census into the build tree and checks rows == listing
  tests and two runs byte-identical.
