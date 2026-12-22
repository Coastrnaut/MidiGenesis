# Quickstart: MG-3314

Build `mg_core_tests test_composer_workbench`, then through the test token:
`ctest --preset agent-ninja-release -R "^(core\.edit_impact|core\.ab_audition|test_composer_workbench)$"`
(Qt test with QT_QPA_PLATFORM=offscreen). Expected: all pass; `edit_impact_check: OK`.
