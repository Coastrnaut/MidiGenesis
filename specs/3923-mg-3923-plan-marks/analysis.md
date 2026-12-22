# Analysis: The song's plan comes back from its MIDI file (MG-3923), 2026-12-22

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| I1 | Inconsistency | LOW | plan §Test, MG-2119 tasks T012 | The test file sits in tests/cli/studio/export, not tests/core_standalone as the 2119 tasks named; the test name is kept. | Keep; noted in plan §Test (it drives `studio export`). |
| C1 | Coverage | LOW | spec FR-001 (package), tasks T002 | The package's full_composition.mid is changed but not read back in the new test. | Covered by the existing marks check in studio_export_production.cmake (chord/role only); add a package read-back step to T002. |

**Coverage**: FR-001 T004 (T002 checks mid; package per C1); FR-002 T002; FR-003 T002; FR-004 T002; FR-005 T002; FR-006 T006.
SC-001..003 T002. 6/6 FR, 3/3 SC (100%).
**Constitution**: no core change; default bytes unchanged; planted fault present; offline. No issue.
**Metrics**: 6 requirements, 3 success criteria, 6 tasks, 0 ambiguities, 0 duplications, 0 critical.
**Next**: implement, with C1 folded into T002.
