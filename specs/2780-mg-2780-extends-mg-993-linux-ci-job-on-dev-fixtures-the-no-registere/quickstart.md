# Quickstart: MG-2780

1. `cmake -DROOT=. -DWORK=build/scratch/r8_507 -DPART=ac01 -P tests/governance/portability/ci_workflow_separation_test.cmake`, then `-DPART=ac03`: the two OK lines of contracts/workflow-separation-check.md.
2. After `cmake --preset windows-msvc-ninja`: `ctest --preset agent-ninja-release -R "^backlog\.r8_507\.ac0[13]$"` -> 2/2.
3. `git diff <base> -- .github CMakePresets.json src` is empty.
