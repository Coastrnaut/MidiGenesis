# Analyze report: MG-1017 (F36)

Run 2026-12-09 through /speckit-analyze on spec.md, plan.md and tasks.md (with research.md, data-model.md,
contracts/sources-check.md and the constitution). No extension hooks are registered. Implementation stays gated on
MG-1013.

## Findings

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| F1 | Inconsistency | HIGH | spec FR-012 vs research R5, T015 | FR-012 said no docs/lab/paper file is read, but citations.py, the equivalence oracle, needs the paper's rule file `docs/lab/paper/tools/integrate.py` (the MG-663 tests pass it the same way). | Fixed: FR-012 allows that one read-only file, with its sha256 checked before and after; R5 and T015 name it. |
| F2 | Inconsistency | MEDIUM | spec US5 AS1, SC-001 | The spec spoke of "4 of 4 planted roots", but MG-663 has one fixture root and its tests plant variants at run time. | Fixed: 1 fixture root plus 4 planted variants, so 5 of 5 roots. |
| A1 | Ambiguity | MEDIUM | spec US5 AS2 | "the rule version the historical report used": historical reports record no rule version. | Fixed: a planted rule version 2 changes one condition; the test reports `method-mismatch` naming version 2 against the oracle's rule. |
| U1 | Underspecification | LOW | T007 | The link-closure listing method is described but not tried. | Accepted: T007 settles it at implement time. The configure-time guard already stops Qt and network links, so the test is a second proof. |
| U2 | Underspecification | LOW | US6, T016 | The caller search must prune out/r6-holdout. | Accepted: T016 says so (holdout rule of the brief). |
| G1 | Coverage | LOW | SC-004 "0 connection attempts" | There is no run-time spy for the native command. | Accepted: FR-009 states that with no network library linked, no attempt is possible. F39's transport spy covers product paths, not this tool. |

There are no CRITICAL findings. There are no constitution conflicts: offline, Qt-free, C++/CMake, and Python only
as the existing oracle until X06.

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T004 |
| FR-002 | T005, T006 |
| FR-003 | T002, T003, T008 |
| FR-004 | T008, T009 |
| FR-005 | T010 |
| FR-006 | T011, T012 |
| FR-007 | T013, T014 |
| FR-008 | T004, T009 (two runs byte-identical) |
| FR-009 | T007 |
| FR-010 | T015 |
| FR-011 | T016 |
| FR-012, SC-006 | T019 |
| FR-013 | T001, T003, T017 |
| SC-001 | T015 |
| SC-002 | T009 |
| SC-003 | T014 |
| SC-004 | T007 |
| SC-005 | T016 |

All 19 requirements map to at least one task. T018 is the verification task.

## Metrics

- 13 FRs, 6 SCs, 19 tasks; coverage 100%.
- Ambiguities: 1 (fixed). Duplications: 0. Critical: 0. High: 1 (fixed).

## Next actions

/speckit-implement waits until the lead reports MG-1013 done (T001).
