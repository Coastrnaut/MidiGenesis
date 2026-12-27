# Quickstart: MG-3111

1. Build mg_core_tests through the build token (`--target mg_core_tests`).
2. `ctest -R "^backlog\.mg_3111\.ac01(_unchanged|_refusals|_planted)?$"` -> 4 pass.
3. Regression regex of plan.md -> pass (studio steering tests in the Qt preset).
