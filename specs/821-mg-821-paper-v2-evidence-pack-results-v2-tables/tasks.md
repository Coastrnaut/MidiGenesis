# Tasks: Paper v2 evidence pack, Results v2 tables (MG-821)

**Input**: spec.md, plan.md, data-model.md, contracts/tables-cli.md, research.md, quickstart.md
**Tests**: test-first; the three named tests `governance.r6_tables_render`, `governance.r6_tables_deterministic`,
`governance.r6_tables_all_outcomes` (one file, one case per test).

## Phase 1: Setup

- [X] T001 Write the synthetic scenario (one entry per evidence weight and per outcome support, null, contrary, not_estimable, not_run with no folder, one reanalysis entry, one p below 0.001, one family of two contrast members) in tests/r6/paper/tables/fixtures/scenario.json
- [X] T002 [P] Write the four table specs (`midigenesis.r6.table_spec.v1`; results-summary entries `"all"`, recorded-llm-a10 E56/E57/E58, concession-reruns E01/E03/E06/E07/E08/E11/E60/E63/E64/E65, mechanism-results E29/E31/E50; columns [{heading, field, places}], numbers [field in {estimate, interval, mde, p_raw, adjusted_p, n, outcome}]) in docs/lab/engineering/rounds/round6/evidence-release/table-specs/*.json

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/r6/paper/tables/test_tables.py with the planting helper (claims_common.plant from the scenario, `claims holm`, then `tables` into a temporary out folder), a fragment re-parser (markers, sha256 over the LF content, rows) and the three cases render, deterministic, all_outcomes; they fail before T005
- [X] T004 Register the three tests through one foreach in tests/r6/experiments.cmake and add test_tables.py to the honesty reasons and tests/r6/paper/tables/ to the no_python_tooling allow-list where those checks require it

## Phase 3: User Story 1 - Render the tables (P1)

**Independent test**: `governance.r6_tables_render`

- [X] T005 [US1] Add `table_specs`, `table_rows`, `render_value`, `fragment`, `numbers_md` and `tables_main` plus the `tables` dispatch (exit 0/2/3/5 per contracts/tables-cli.md; nothing written on a non-zero exit; never under docs/lab/paper/) in scripts/experiments/evidence.py
- [X] T006 [US1] Render case: every number re-parses to `Decimal(repr(v)).quantize(places, ROUND_HALF_EVEN)` of its result value, adjusted p from family-table.json (`-` without family), planted docs/lab/paper/ unchanged, refusals (missing family table exit 3, unknown entry/field/schema exit 5, registry problem exit 5, nothing written on any refusal), numbers.md holds exactly the published fields of support/null/contrary entries sorted and once each, a title holding `|` stays one row, and evidence.py imports no network module, in tests/r6/paper/tables/test_tables.py

## Phase 4: User Story 2 - Determinism (P1)

**Independent test**: `governance.r6_tables_deterministic`

- [X] T007 [US2] Deterministic case: two renders (one into a fresh folder) byte-identical, marker sha256 equals content sha256, no path or timestamp in any output, in tests/r6/paper/tables/test_tables.py

## Phase 5: User Story 3 - Every outcome (P1)

**Independent test**: `governance.r6_tables_all_outcomes`

- [X] T008 [US3] All-outcomes case: each registered entry has one results-summary row with the same columns, outcome word and reason (`not_run` without result), reanalysis label, intervals absent for census/check/by_construction; a planted missing row or changed number is detected by the re-parser; a mock pipeline check result is never a row (FR-008); compare tests/r6/paper/tables/golden/results-summary.md
- [X] T009 [US3] Write the golden fragment tests/r6/paper/tables/golden/results-summary.md from a reviewed render of the scenario

## Phase 6: Polish

- [X] T010 Add a `tables` row to scripts/experiments/README.md and run the three tests plus `^(governance|docs)\.` through the build token (done: full Release ctest on e5a1977ea after merging main 6547fe969: 1641 of 1643 passed, every feature test and every governance and docs test among them; test_professional_mode and research.r6_e15 failed outside this group and are rerun alone)

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006, T007, T008 -> T009 -> T010. All three stories share T005; their test
cases are independent of each other.

## Parallel

T001 and T002 touch different files. T006-T008 are cases of one test file (sequential edits).

## Strategy

MVP is US1 (render plus refusals); US2 and US3 add checks over the same renderer. No run of record: MG-826 renders the
committed fragments from the real results after MG-769.
