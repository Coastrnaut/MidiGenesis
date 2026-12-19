# Quickstart: MG-1300

Build `mg_core_tests` and `mg_qt_tests`, then
`ctest --preset agent-ninja-release -R "backlog\.cap_0014\.|test_key_custody_recovery|test_claude_connect"`.
Expected: pass; 0 model-list calls for wrong values (1 for the plant); 0 canary files (1 for the plant); readiness
lines "Connection: connected ..." and "Plan check: invalid (...)".
