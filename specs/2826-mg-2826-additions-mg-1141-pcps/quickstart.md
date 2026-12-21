# Quickstart (MG-2826)

Build `mg_core_tests` and `test_real_validation_role_outcomes`; run
`ctest -R "^(core\.role_run_report|core\.role_fallback_outcomes|qt\..*real_validation_role_outcomes.*)$"`. Expected: all pass; the core check
prints the bass line `bass: truncated, fallback used` and `role_run_report_check: OK`.

## Results 2026-12-21 (slot 5, Windows, Release, agent-ninja-release)

- Passed: core.role_run_report, core.role_fallback_outcomes, test_real_validation_role_outcomes.
- Found while testing: the generation specialists' provider requests (form, melody, bass, rhythm, orchestrator) carry no role label (MG-833 field empty); the check finds the bass request by its system prompt. Left unchanged here (outside this feature).
- AC-4 (audio and a person) is out of scope.
