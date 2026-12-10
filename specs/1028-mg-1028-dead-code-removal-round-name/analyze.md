# Analyze report: MG-1028

Run of /speckit-analyze (Skill tool) over spec.md, plan.md, tasks.md and the constitution, 2026-12-09, before
implementation. Findings were fixed in the same commit where the disposition says "fixed".

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| F1 | Inconsistency | MEDIUM | plan.md Summary/Scale, tasks.md T011 vs data-model.md | Plan and T011 said nine registration identifiers; data-model lists eight (the nine round files minus none: 8 `.cpp` files register one each) | fixed: eight in plan and T011 |
| U1 | Underspecification | MEDIUM | tasks.md T015, research R2 | "unused functions from a /W4 build log" cannot find anything: C4505/C5245 are already errors under /WX, so unused static and anonymous-namespace functions cannot exist; the real candidates are `inline` header functions and non-static functions | fixed: T015 and R2 search header `inline` and non-static functions by name |
| A1 | Ambiguity | LOW | data-model.md recorded list, tasks.md T003 | "base revision" of the recorded subcommand list not tied to a commit | fixed: T003 names the T001 merge commit (same base as T020) |
| C1 | Coverage/Order | LOW | tasks.md T007 | The real-tree name check is committed red until the renames land | fixed: T007 states T008..T013 follow in the same session; no report with it red |
| I1 | Inconsistency | LOW | spec FR-011 vs user input (parity record) | Brief mentioned a parity record; research R4 shows none is needed for add_test registrations | kept as designed (FR-011 states it, checklist CHK013) |
| D1 | Dependency | LOW | spec Assumptions, tasks T001 | Candidate list depends on the G6 merge content (G6 still running at 54345d5d9) | kept: T015 re-derives the list after the merge; implement waits for the lead |

No CRITICAL or HIGH findings. Constitution alignment: no conflict (tooling only; test-first; honest reporting of kept
candidates).

## Coverage

| Requirement | Tasks |
|---|---|
| FR-001 | T008 |
| FR-002 | T010, T011 |
| FR-003 | T012 |
| FR-004 | T011, T012, T023 |
| FR-005 | T014 |
| FR-006 | T015 |
| FR-007 | T016, T017 |
| FR-008 | T018, T019 |
| FR-009 | T004, T006, T007, T013 |
| FR-010 | T003, T005, T006, T013 |
| FR-011 | T006 |
| FR-012 | T019, T023 |
| FR-013 | T020 |
| SC-001..SC-007 | T013, T014, T019, T020, T022, T023 |

Metrics: 13 FR, 7 SC, 24 tasks, coverage 100%, ambiguities 1 (fixed), duplications 0, critical 0. Unmapped tasks:
T001, T002 (setup), T021 (census input), T022 (product-unchanged proof) support SC/FR indirectly.
