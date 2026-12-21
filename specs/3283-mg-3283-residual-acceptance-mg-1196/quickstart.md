# Quickstart: MG-3283

Build mg_qt_tests and mg_core_tests; `ctest --preset agent-ninja-release -R "^(test_s5a_findings|core\.studio_critique_s5a|core\.s5a_reference|cli\.studio_critique_s5a_loopback|cli\.studio_critique_facts|core\.studio_critique_facts)$"`.
Expected: planted findings 1 accepted, 4 rejected with their reasons; facts_text equal to the facts command; the frozen text unchanged.
