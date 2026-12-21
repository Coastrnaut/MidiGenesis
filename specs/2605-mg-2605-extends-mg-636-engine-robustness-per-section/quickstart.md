# Quickstart: MG-2605

Build `mg_core_tests`, then run
`ctest --preset agent-ninja-release -R "^(backlog\.r8_332\.ac01_validation_and_compiler_codes_separate|core\.engine_robustness)$"`.
Expected: `fallback_stage_check: OK` and `engine_robustness_check: OK`.
