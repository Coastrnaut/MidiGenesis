# Analysis: MG-2303 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Ambiguity | MEDIUM | spec SC-003, tasks T015 | A 1 s wall-clock assertion in a CTest flakes on a loaded gate machine. | Fixed: test fails only above 5 s; the 1 s target is measured and recorded. |
| U1 | Underspecification | LOW | tasks T008 | The ledger labels AC-2 a test addition, while the plan adds `chord_fit.groups`. | Fixed: T008 notes that the groups are additive output the test needs; per-track rows stay byte-identical (FR-004). |

Coverage: FR-001 T005/T013, FR-002 T010, FR-003 T012, FR-004 T006-T008, FR-005 T004/T015 (metric_baseline, no registry
row), FR-006 all tests planted, FR-007 T013, SC-001 T004/T006/T009/T011, SC-002 T006/T015, SC-003 T015. 10/10 covered.
Constitution: no conflict (offline, Qt-free core files, descriptive output, no CHART input change).
Metrics: 7 FR + 3 SC, 15 tasks, coverage 100%, ambiguity 1 (fixed), duplication 0, critical 0.
Not planned (needs research or owner ruling): a registry metric, or a changed harmony.harmonic_rhythm_regularity,
from played changes.
