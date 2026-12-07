# Specification Analysis Report: MG-916

Read-only cross-check of spec.md, plan.md and tasks.md (2026-12-07).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Ambiguity | MEDIUM | tasks.md T007 | The `git log --format=%H` form cannot pass proc.h's quoting (% refused) | Resolved in T007: `--pretty=oneline --no-abbrev-commit`; record as a known difference in equivalence.md |
| U1 | Underspecification | LOW | spec.md FR-007, tasks.md T012 | No CTest name for the cli.md stale check beyond the goldens step | Covered by evidence.r7_build_record (T013); a governance test for cli.md may follow when evidence.py cli-reference is retired (MG-964) |
| C1 | Coverage | LOW | spec.md FR-009 | "evidence.py unchanged" has no task | Constraint; checked by the merge diff |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 | yes | T006-T008 |
| FR-002 | yes | T003 |
| FR-003 | yes | T003 |
| FR-004 | yes | T007 |
| FR-005 | yes | T009-T010 |
| FR-006 | yes | T003, T010 |
| FR-007 | yes | T011-T013 |
| FR-008 | yes | T004, T008 |
| FR-009 | partial | T015 (governance test), C1 |
| FR-010 | yes | T002, T014 |
| SC-001..004 | yes | T006, T009, T013, T015 |

**Constitution alignment**: no conflict. **Unmapped tasks**: none.
**Metrics**: 10 FR + 4 SC; 15 tasks; coverage 100% of buildable requirements; ambiguity 1 (resolved); duplication 0;
critical 0.
**Next actions**: implement after MG-915; no blocker.
