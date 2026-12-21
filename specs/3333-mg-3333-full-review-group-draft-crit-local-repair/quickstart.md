# Quickstart: MG-3333

Build mg_core_tests and mg_studio_tests through the build token, then:
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.reviewer_dashboard|core\.visualization_integration|test_reviewer_dashboard_panel)$"`
Expected: pass; the planted rounds produce each of the four reasons and only the real repair is counted resolved.

## Results
2026-12-21, slot 7, build/windows-msvc-ninja Release: all pass in one targeted run (32 tests, 0 failed apart from governance.interface_index before the index regeneration, see the last id). core.reviewer_dashboard (2 resolved, 6 planted rounds not resolved with their reasons: no stored version, unreadable
version, no note changed in the bars, outside the bars, worse deviation, another track), test_reviewer_dashboard_panel
(unchanged expectations), core.visualization_integration.
