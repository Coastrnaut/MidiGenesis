# Contract: build record (MG-916)

| command | options | result | exits |
|---|---|---|---|
| build check record\|after-products\|configurations | --root DIR | CheckVerdict | 0 verdict, 2 usage, 3 io, 5 invalid JSON |
| build freeze | --check-only (required), --commit REV (default main), --root DIR | FreezeVerdict | 0 verdict, 2 usage (no --check-only, --rebuild, --rehearse, unknown commit), 3 io, 5 invalid JSON |

Text output (without `--json`): `evidence build <check>: OK` for ok and pre_freeze.

Generator: `mg_core_tests r6_studio_catalog_check cli_reference docs/lab/engineering/rounds/round6/evidence-release/cli.md [--write]`
prints `r6_studio_catalog_check: OK` when the file equals a fresh rendering (or after writing), else
`FAIL stale ...`.
