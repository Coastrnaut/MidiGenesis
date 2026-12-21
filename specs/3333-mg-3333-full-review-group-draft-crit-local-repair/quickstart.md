# Quickstart: MG-3333

Build mg_core_tests and mg_studio_tests through the build token, then:
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.reviewer_dashboard|core\.visualization_integration|test_reviewer_dashboard_panel)$"`
Expected: pass; the planted rounds produce each of the four reasons and only the real repair is counted resolved.
