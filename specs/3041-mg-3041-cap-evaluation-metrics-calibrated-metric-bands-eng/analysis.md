# Analysis: MG-3041 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix applied |
|----|----------|----------|----------|---------|-------------|
| A1 | Underspecification | HIGH | tasks T005, T011 | the `byRole` JSON was built in src/cli/main.cpp, so the core `planted` case could not check the real report | `roleMetricsJson(c)` moves into core (role_metrics.h/.cpp) with the same entry shape as `--all` ({value, unknown, confidence, explanation}); the CLI only places it under `byRole`; T011 checks that JSON |
| A2 | Coverage | MEDIUM | spec FR-004 / SC-002 vs T009 | the CLI test compares key counts only | Equality is proved in core (T007) against `listedMetricValues`, and T004 makes `--all` use `listedMetricValues`, so the CLI equality follows; stated in T009 |
| A3 | Consistency | LOW | plan.md | `--melody-track` keeps the old `--all` path; per-role never uses it | Stated in T004 and FR-003 already |
| A4 | Non-regression | LOW | src/cli/main.cpp:234 usage text | no test or doc compares the usage line (searched tests and docs) | No extra task |

Coverage: FR-001 T004/T005/T009; FR-002 T003/T006; FR-003 T003/T005/T007; FR-004 T004/T007; FR-005 T002 comment, T010 docs (no reader added); FR-006 T011; SC-001 T007/T009; SC-002 T007; SC-003 T011; SC-004 T004/T012. 6 FR + 4 SC, 12 tasks, 100%.
Constitution: no conflict (Qt-free core helpers; the registry engine stays the one source: src/analysis is not in the core.r6_registry_report scan of src/cli, src/cli_ws, src/mcp, tests/core_standalone/r6_registry_report_check.cpp:88-95). Ambiguities 0, duplications 0, critical 0.
