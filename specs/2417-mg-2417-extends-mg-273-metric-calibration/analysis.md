# Analysis: MG-2417 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| U1 | Underspecification | MEDIUM | tasks T003, T006 | "equals the pre-change output" cannot be computed inside one build. | Fixed: compare flag absent vs false, and keep the existing goldens (test_mcp_evaluation slots, cli.r6_studio_screen) as the default-output check. |
| A1 | Ambiguity | LOW | tasks T005 | `weightProfileFor` refuses ungated range profiles; the test must not fail on that. | Fixed: error results ignored, only the registry is checked. |
| C1 | Coverage | LOW | spec US2 s1, tasks T008 | The bundle path only copies the option; no bundle-level test. | Kept: the bundle calls the same engine function T006 tests; a bundle test would need the export path (not worth it). |

Coverage: FR-001 T003/T004, FR-002 T006-T008, FR-003 T005, FR-004 T003/T006/T009, FR-005 T009 and plan; SC-001 T003,
SC-002 T006, SC-003 T005. 8/8 covered. Constitution: Qt-free core, offline, no value/band/threshold/registry change.
Research ruling: none for the plan; FR-005 marks calibration-data or range changes the CHART would read as needing one.
Metrics: 5 FR + 3 SC, 9 tasks, coverage 100%, critical 0, high 0.
