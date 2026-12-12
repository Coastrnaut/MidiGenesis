# Specification Analysis Report: MG-1007

Run 2026-12-09 over spec.md, plan.md, tasks.md (with research.md, data-model.md, contract) and the constitution.
Read-only pass; findings feed implement.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Inconsistency | MEDIUM | spec FR-009, census header | FR-009 says "no reviewer in the census"; the census has two columns, `reviewer_1` and `reviewer_2`. | Implement: a row counts as reviewed only when `reviewer_1` is filled (and `reviewer_2` too for critical rows, as MG-1005 requires). No spec change needed (wording covers both). |
| A2 | Underspecification | LOW | spec Edge Cases, research R4 | "unknown schema line" for the census: the census starts `# schema mg.test_census/1`. | Implement exact match on that first line, then header by name (extra columns tolerated). |
| A3 | Coverage | LOW | SC-004 | Path privacy rests on census placeholders; the catalog adds no path. | T012 driver greps outputs for the checkout root. Covered. |
| A4 | Underspecification | LOW | FR-006 | Order of denominator lines not stated. | Sort by capability, then config, then platform (FR-010 "sorted"). |
| A5 | Coverage | LOW | US2, T007 | "rename covered by a removal successor" needs both the removal list and the previous catalog in one run. | Self-test case runs with both inputs. |

**Coverage Summary Table**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T001, T002, T005 |
| FR-002 | yes | T003, T004, T005 |
| FR-003 | yes | T004, T005 |
| FR-004 | yes | T004, T005 |
| FR-005 | yes | T004, T006 |
| FR-006 | yes | T007, T008 |
| FR-007 | yes | T007, T008 |
| FR-008 | yes | T009, T010 |
| FR-009 | yes | T004, T005, T009 |
| FR-010 | yes | T001, T012 |
| FR-011 | yes | T011, T012, T013 |
| FR-012 | yes | T001, T004 |
| SC-001..004 | yes | T012, T014 |

**Constitution Alignment Issues**: none (Qt-free tool, offline, no process start, honest marking, no reviewer written).

**Unmapped Tasks**: none.

**Metrics**: 12 FR + 4 SC; 14 tasks; coverage 100%; ambiguity 2 (A2, A4); duplication 0; critical 0; high 0.

**Next Actions**: proceed to implement; apply A1, A2, A4 and A5 in the code and self-test.
