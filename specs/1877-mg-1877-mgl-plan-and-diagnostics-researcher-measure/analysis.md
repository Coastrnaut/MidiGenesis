# Specification Analysis Report: MG-1877

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T004 | No runtime pin set (glibc-2.39, glibc-2.43, macOS) holds an association-auc capture, so only the Windows capture changes | Note in evidence; nothing else to update |
| U2 | Underspecification | LOW | tasks.md T003 | The parity oracle file is a Python oracle under tests/ (allowed: the stats parity oracle stays until governance.r6_stats_parity covers every method) | Keep the edit to one line |

**Coverage**

| Requirement | Has Task? | Task IDs |
|---|---|---|
| FR-001 counts beside estimate | yes | T002, T005 |
| FR-002 counts after dropping | yes | T002, T005 |
| FR-003 other outputs unchanged | yes | T006 (r7_stats_association captures) |
| FR-004 parity oracle | yes | T003 |
| FR-005 test with planted failure | yes | T005 |
| FR-006 catalog unchanged | yes | T002, T006 (interface index) |
| SC-001..SC-003 | yes | T005, T006 |

**Constitution**: no conflict (studio layer only, Qt-free core untouched, capture change explicit, offline).

**Metrics**: 6 FR + 3 SC; 6 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next actions**: proceed to `/speckit-implement`.
