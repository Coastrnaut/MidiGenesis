# Quickstart: MG-1961

1. Build `mg_core_tests` through the build token (see CLAUDE.md slot rules).
2. `ctest --preset agent-ninja-release -R "^ai\.refused_plan_fix_staged$"` prints `refused_plan_fix_check: OK`.
3. Regressions: `ctest -R "refused_plan|llm_plan|fixit|song_plan"`.
