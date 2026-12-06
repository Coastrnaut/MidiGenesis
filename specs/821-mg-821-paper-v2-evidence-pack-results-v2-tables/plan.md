# Implementation Plan: Paper v2 evidence pack, Results v2 tables

**Branch**: `feat/mg-800-824-paper-pipeline` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

A `tables` subcommand in scripts/experiments/evidence.py renders the Results v2 tables from the result files (through
`results_build`, the R6-058 registry), the experiments file and the R6-242 family table (`family-table.json`), using
four table specs in docs/lab/engineering/rounds/round6/evidence-release/table-specs/. It writes one marked Markdown
fragment per spec and a numbers file to evidence-release/tables/. Tests in tests/r6/paper/tables/ plant roots with
claims_common.plant (synthetic result sets over every weight and outcome, described in fixtures/scenario.json), run
`claims holm` then `tables`, re-parse every fragment and compare a golden summary.

## Technical Context

**Language/Version**: Python 3 standard library (`json`, `decimal`, `hashlib`), `python -I`
**Primary Dependencies**: evidence.py (`results_build`, `freeze.load`, `Fail`, `atomic_write`, exit codes), the
family table written by `claims holm` (MG-820)
**Storage**: evidence-release/table-specs/*.json (committed specs); evidence-release/tables/ (output, rendered by
MG-826)
**Testing**: governance.r6_tables_render, governance.r6_tables_deterministic, governance.r6_tables_all_outcomes (one
test file `tests/r6/paper/tables/test_tables.py <case>`, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64 (any Python 3)
**Project Type**: script tooling for the evidence pack
**Performance Goals**: under 1 s for 42 entries
**Constraints**: no src/ change; offline; never writes docs/lab/paper/; deterministic bytes
**Scale/Scope**: about 150 lines in evidence.py, 4 spec files, one test file with a fixture and a golden

## Constitution Check

- Qt-free core untouched; no C++ change: PASS. Python only in scripts/experiments and tests (one subcommand added to an
  existing file, one test file): PASS. Offline, 0 USD: PASS. No fabricated evidence (synthetic fixtures only, never
  committed as results): PASS. docs/lab/paper/ read-only: PASS.

## Design

1. `table_specs(root)`: read every *.json of table-specs/ (sorted); schema `midigenesis.r6.table_spec.v1`; fields id,
   title, entries (`"all"` or ids), columns [{heading, field, places}], numbers [field]; unknown entry or field -> exit
   5; missing folder -> exit 3.
2. `table_rows(root, family_table)`: `results_build` rows (problems -> exit 5) plus `adjusted_p` from the family table
   members (by id), `n` from primary.n_units, `label` ("re-analysis of units X8 already examined" for reanalysis),
   `interval` cleared for census, check and by_construction, `outcome` = recorded outcome or `not_run`, reason.
3. `render_value(v, field, places)`: None -> `-`; p fields (`p_raw`, `adjusted_p`) below 0.001 -> `< 0.001`; numbers
   -> `Decimal(repr(v)).quantize(10**-places, ROUND_HALF_EVEN)`; intervals `[lo, hi]`; ints as is; strings escaped.
4. `fragment(spec, rows)`: Markdown table (cells escape `|` as `\|`, line breaks become spaces); content sha256 over
   LF UTF-8; marker lines carry `lineage=r6:table/<table-id>` (the MG-796 lineage record id of the table).
5. `numbers_md(specs, rows)`: for each spec's numbers and each entry of the spec whose outcome is support, null or
   contrary (sorted by entry, then field, each number once), a line
   `- E-NN/<field>: <!-- r6:num E-NN/<field> -->value`.
6. `tables_main(args)`: `--root`, `--out`, `--family-table`; writes atomically; prints `{"outcome": "tables_written",
   "tables": n, "numbers": k}`.

## Project Structure

```text
scripts/experiments/evidence.py                                        tables subcommand (MG-821)
docs/lab/engineering/rounds/round6/evidence-release/table-specs/*.json  4 table specs
tests/r6/paper/tables/test_tables.py                                   the three named tests
tests/r6/paper/tables/fixtures/scenario.json                           synthetic entries and outcomes
tests/r6/paper/tables/golden/results-summary.md                        golden summary fragment
tests/r6/experiments.cmake                                             registration
```
