# Tasks: Family D slice f (paper citation tests and helpers disposed)

**Input**: specs/1083f-mg-1083f-paper-citation-tests/ (spec.md, plan.md, research.md, data-model.md)

## Phase 1: Setup

- [ ] T001 Recount the assertion sites of tests/r6/paper/citations/test_citations.py (`self.assert*`/`self.fail(` calls, `check(`-style calls, assert statements, per line) and the FAIL exits of tests/r6/paper/claims/residual_family_holm_once.py into specs/1083f-mg-1083f-paper-citation-tests/evidence/disposition.md

## Phase 2: User Story 1 - Disposition (P1)

- [ ] T002 [US1] Write one row per site (file, line, assertion, subject citations.py | evidence.py | oracle_evidence.py | fixture | other, route kept-T4 | retires-with-MG-1084 | converted) in specs/1083f-mg-1083f-paper-citation-tests/evidence/disposition.md; no retained-Python subject routed converted
- [ ] T003 [P] [US1] List every tracked importer of tests/r6/runner/tmpclean.py (`from tmpclean import` / `import tmpclean`, outside specs/ and docs/lab/) with its census class and successor in the same record

## Phase 3: User Story 2 - Outcome and census (P2)

- [ ] T004 [US2] Record the outcome in the MG-1083f row's assertions column of tests/governance/r8/family_d_slices.tsv; census and map rows unchanged

## Phase 4: Polish

- [ ] T005 Run governance.r8_python_census(_selftest), governance.r6_citations_* and governance.r6_family_holm_once through the test token; note results in specs/1083f-mg-1083f-paper-citation-tests/quickstart.md

## Dependencies

T001 → T002; T003 and T004 independent; T005 last.

## Implementation strategy

US1 is the deliverable; US2 is a one-line data edit.
