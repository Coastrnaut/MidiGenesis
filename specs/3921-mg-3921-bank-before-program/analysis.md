# Analysis: Bank select comes before the program (MG-3921), 2026-12-22

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| C1 | Coverage | LOW | spec Edge Cases, tasks T002 | The lone MSB or LSB and the after-tick-0 bank edge cases are not in the fixture. | They follow from one stable partition. Add a lone-LSB part to the fixture in T002 if it is cheap; otherwise leave it as is. |
| I1 | Inconsistency | LOW | spec FR-004, T001 | FR-004 claims the bytes are kept; T001 checks the goldens only for LSB-first songs. | It is the same set. No change. |

**Coverage**: FR-001 T002, T004; FR-002 T002; FR-003 T002 (order check), T005 (product fault); FR-004 T001, T005 (touched-area tests);
FR-005 T002. SC-001..003 T002, T005. 5/5 FR and 3/3 SC covered (100%).
**Constitution**: mg_core only; V1/V2 kept; the documented byte change is the defect fix; planted faults present. No issue.
**Metrics**: 5 requirements, 3 success criteria, 5 tasks, 0 ambiguities, 0 duplications, 0 critical.
**Next**: implement.
