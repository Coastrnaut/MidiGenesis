# Quickstart: MG-810

1. Build Release (`agent-ninja-release`), re-run `cmake --preset windows-msvc-ninja` after the test registration.
2. `ctest --preset agent-ninja-release -R "^governance\.r6_operator_skills_(lint|commands|cover)$"`.
3. In the research worktree, `/r6-plan-experiment E01` shows the plan table and stops.
