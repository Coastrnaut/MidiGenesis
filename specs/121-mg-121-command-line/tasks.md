# Tasks: MG-121 Command line

**Input**: spec.md, plan.md
**Tests**: required (constitution §V). `[x]` = verified by gate evidence in `.autonomy/evidence/MG-121/`.

- [x] T001 Write tests in tests/CMakeLists.txt (red: .autonomy/evidence/MG-121/red-phase-ctest.log)
- [x] T002 Implement the CLI commands
- [x] T003 Green; gate Debug/Release; record evidence

## Dependencies

Tests before implementation; gate run after all tasks; evidence recorded last.

## Follow-up (2026-12-03, paper/code mismatch item 13)

- [x] F001 `midigenesis analyze FILE --all` reports every registered metric (same entry shape, sorted keys) plus
  `metricCount`; the default output is unchanged. CTest `cli.analyze_all_metrics` (tests/scripts/analyze_all_check.py)
  checks the count against docs/metrics/metric-registry.json. Evidence: .autonomy/evidence/MG-121/fix-item13-analyze-all-{red,green}.log.
  spec.md and plan.md are left as gated.
