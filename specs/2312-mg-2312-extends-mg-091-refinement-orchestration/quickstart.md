# Quickstart: MG-2312

Build `mg_core_tests`; run `ctest --preset agent-ninja-release -R "^backlog\.r8_039\.ac0[12]$|^test_evolution$"` through
the test token (test_evolution is a Qt test: QT_QPA_PLATFORM=offscreen). Expected: `refinement_trace_check: OK` twice.
