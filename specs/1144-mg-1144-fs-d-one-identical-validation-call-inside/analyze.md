# Analyze: MG-1144 (2026-12-10)

| ID | Category | Severity | Location | Summary | Disposition |
|----|----------|----------|----------|---------|-------------|
| I1 | Inconsistency | HIGH | spec US2 AS2 vs research R4 | Spec said the last P+ request "asks for the final answer"; plan adds no extra text | Fixed: AS2 states the Nth request carries the same feedback sentence, no extra text |
| I2 | Conflict | HIGH | spec FR-002 vs plan `draftValidator` seam | "No arm-specific validator" vs a validator override seam | Fixed: FR-002 allows the override only as a test seam unreachable from any CLI option |
| A1 | Ambiguity | MEDIUM | spec FR-006 | MG-1101 final turn "counted inside N" read as applying to P+ | Fixed: N bounds T with the final turn inside it; P+ has no final turn |
| C1 | Coverage | MEDIUM | tasks T003 | Core cases run on gate builds only (B6) | Fixed: T007 repeats them in the qt test; checkpoint reworded |
| C2 | Coverage | LOW | tasks | FR ids not named on tasks | Fixed: FR refs added to T003-T005, T009, T014, T015, T019, T022 |
| U1 | Underspec | LOW | contracts/result-fsd.md | `issue_text_pinned` field not named in spec FR-010 | Open (LOW): contract detail, covered by FR-004/FR-010 wording |
| D1 | Dependency | MEDIUM | plan, tasks T001 | MG-1133 not yet specified in this branch; the bound N field and sentence constants are named only at implement | Open (MEDIUM): T001 records the names after the predecessor merges |

Coverage: 13/13 FR and 6/6 SC have tasks (FR-001 T009; FR-002 T009/T017; FR-003 T004/T005; FR-004 T004/T016/T019;
FR-005 T003/T011; FR-006 T013/T014; FR-007 T012/T015; FR-008 T021/T022; FR-009 T020; FR-010 T010/T020; FR-011 T023;
FR-012 all qt tasks; FR-013 T020). Tasks 25, unmapped 0. Constitution: no conflicts (Qt-free core, mocks never
counted as real, tests first). CRITICAL 0; HIGH 2, both resolved; MEDIUM 3 (2 resolved, D1 open); LOW 2 (1 open).
