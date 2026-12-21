# Quickstart: MG-3792

Build `mg_core_tests`, then `ctest --preset agent-ninja-release -R "^core\.mgl_guide_examples_lint$"`.
Expected: `mgl_guide_examples_lint_check: OK examples=N` with N >= 10. If the reference changed, also run
`^(cli\.mgl_examples_drift|core\.mgl_standalone|core\.songwriter_guide|core\.mgl_validate_engine_preconditions)$`.
