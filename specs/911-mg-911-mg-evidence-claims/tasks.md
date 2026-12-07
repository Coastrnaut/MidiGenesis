# Tasks: `mg_evidence claims holm/table` and `tables render/drift` (MG-911)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/claims-tables-cli.md, quickstart.md
**Tests**: requested (FR-009): `evidence.r7_claims`, `evidence.r7_tables`
**Gate**: G1 merged into this branch and MG-912 T005-T008 done (entries, pyfmt, results build).

## Phase 1: Setup

- [x] T001 Add claims.cpp, claims_commands.cpp and tables.cpp to tools/evidence/CMakeLists.txt (claims_commands.cpp registers the tables commands too); declare claimsCommands() in tools/evidence/commands.h and append them in tools/evidence/commands.cpp
- [x] T002 [P] Add docs/cli/schema/evidence-claims.schema.json, one schema per area as G1 did, covering the four commands
- [x] T003 [P] Write tests/evidence/claims/oracle.py, one oracle for claims and tables (python -I; call claims_main, tables_main, drift_main with explicit paths on a copy; print stdout, exit and the written file list) (research D6)
- [x] T003a Allowlist tests/evidence/claims/oracle.py in tools/repo_check/checks/no_python_tooling.cpp as Temporary entries with successor MG-962 (the Python removal), as G1 did for tests/evidence/registry/oracle.py
- [x] T003b Register any planted sha256-like literal of the new test scripts as `input` in tests/fixtures/pins-manifest.json when the governance pin check reports it

## Phase 2: Foundational

- [x] T004 Extend tools/evidence/pyfmt.h/.cpp with `%.6g` (Python exponent form), the half-even quantize of the shortest repr at 0..6 places (sign kept, `format(q, "f")`), and `render_value` rules: None or [] -> `-`; interval as `[a, b]`; p_raw/adjusted_p below 0.001 -> `< 0.001`; text whitespace collapsed and `|` escaped (research D3)
- [x] T005 [P] Add hand scanners in tools/evidence/claims.cpp and tools/evidence/tables.cpp for HOLM_BOUND, the inventory heading and unescaped-pipe row split, DRIFT_OPEN, DRIFT_NUM, DRIFT_TOKEN, DRIFT_NUMERAL (lookbehind `[\w.\-]`), DRIFT_COMMENT and DRIFT_HEADING, using the Unicode digit/word/space class helper of MG-910 T005 (research D4)

## Phase 3: User Story 1 - family and claim tables (P1)

- [x] T006 [US1] Implement claimsInputs (experiments file 3; rules/frozen missing 5; rules hash differs 5; results problems 5), member (run = outcome in support/null/contrary and numeric non-bool p_raw), adjust over mg::analysis::holm, familyTable in tools/evidence/claims.h/.cpp (FR-001, FR-002, FR-004)
- [x] T007 [US1] Implement inventoryReasons, statusAfter (R2 order: contrary > newly backed > null > not backed after Holm > untested), claimTable (listed entries with role, unknown reasons, round-level count against the family table's threshold) and claimTableMd in tools/evidence/claims.cpp (FR-003)
- [x] T008 [US1] Register `claims holm|table [--root DIR] [--out DIR]` in tools/evidence/claims_commands.cpp; family-table.json and claim-table.json in the pretty form (FR-010); never write a read-only input (FR-005)
- [x] T009 [US1] Write tests/evidence/claims/claims.cmake: plant a synthetic root (9 entries in non-sorted file order, 3 families, every member outcome and a missing result, a predicate without a bound, an unknown reason) twice; run holm and table on both sides; compare the three files byte for byte; run the four refusals; hash multiplicity_registry.json, frozen.json, the rules, the experiments file and the inventory before and after (SC-001, SC-004); register `evidence.r7_claims`

## Phase 4: User Story 2 - table fragments and numbers (P1)

- [x] T010 [US2] Implement tableSpecs (validation and messages as Python), tableRows (registry rows plus n, adjusted_p, sampling-only interval, re-analysis label; p_raw mismatch 5), tableFragment (sha256 marker), tableNumbers (conflict 5) and tablesRender in tools/evidence/tables.h/.cpp (FR-006)
- [x] T011 [US2] Register `tables render [--root DIR] [--out DIR] [--family-table FILE]` with the docs/lab/paper refusal (exit 2) in tools/evidence/claims_commands.cpp (FR-006)

## Phase 5: User Story 3 - drift check (P2)

- [x] T012 [US3] Implement driftFragments and driftCheck (items, coverage ratio round 4, regions, warning) in tools/evidence/tables.cpp; register `tables drift [--root DIR] [--manuscript FILE] [--tables DIR]` (FR-007)
- [x] T013 [US2] [US3] Extend tests/evidence/claims/oracle.py with the tables steps: on the planted root plus 3 table specs (all entries, a list, every field, places 0..6, published numbers, a half tie), compare every fragment and numbers.md; run the nine planted render refusals; render a manuscript from the fragments and run drift clean, then the five planted edits and the three exit-3 refusals (SC-002, SC-003); they run in `evidence.r7_claims`

## Phase 6: Polish

- [x] T014 Run `ctest -R "^evidence\.r7_claims$"` and the full Release suite through the build token (SC-005); confirm the claims and tables commands start no process and link no Qt or network library (FR-011)

## Dependencies

- Gate -> T001..T005 -> US1 (T006..T009) -> US2 (T010, T011) -> US3 (T012) -> T013 -> T014.
- US2 needs the family table of US1; US3 needs the fragments of US2.

## Parallel examples

- T002, T003 and T005 after T001.

## Implementation strategy

MVP: US1 (claim tables). Then fragments, then drift.

## Phase 7: Convergence

- [ ] T015 Add an entry without a result (unrun member) to the claims scenario of tests/evidence/claims/oracle.py so the families cover all five member outcomes and a missing result per SC-001 (partial)
- [ ] T016 Add the FR-004 refusals to tests/evidence/claims/oracle.py: experiments file missing, rules file missing, frozen.json missing, a results-registry problem, and a family table made under other rules per FR-004 (missing)
- [ ] T017 Add a third table spec with every field and places 0..6 (a half tie included) to the tables scenario of tests/evidence/claims/oracle.py per SC-002 (partial)
- [ ] T018 Add render refusals to tests/evidence/claims/oracle.py so at least 9 kinds are compared (unknown entry, schema, no places, no spec folder, mock result, registry problem, plus the existing ones) per SC-002 (partial)
