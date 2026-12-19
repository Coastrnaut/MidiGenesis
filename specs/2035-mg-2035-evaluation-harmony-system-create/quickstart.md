# Quickstart: MG-2035

Build `mg_core_tests` and `mg_qt_tests` (agent-ninja-release), then run
`ctest --preset agent-ninja-release -R "backlog\.cap_0453|test_orch_counterpoint|section_cadence|voicing|mgl" -j 8 --timeout 900`.

Expected: the three backlog.cap_0453 tests print `harmony_create_check: OK`; the counterpoint, section cadence and MGL
suites pass with only the expectation changes listed in tasks.md.
