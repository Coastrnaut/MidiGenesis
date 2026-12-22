# Quickstart: MG-2778

1. Run both parts against the source tree (no build needed):
   `cmake -DROOT=. -DWORK=build/scratch/r8_505 -DPART=ac01 -P tests/governance/portability/macos_deployment_target_test.cmake`
   and the same with `-DPART=ac02`. Expect the two OK lines of contracts/deployment-target-check.md.
2. Through CTest after `cmake --preset windows-msvc-ninja`:
   `ctest --preset agent-ninja-release -R "^backlog\.r8_505\.ac0[12]$"` -> 2/2 pass.
3. Fault check by hand: delete the `CMAKE_OSX_DEPLOYMENT_TARGET` line from a copy of `CMakePresets.json` in a scratch
   ROOT and run step 1 there: ac01 fails naming `macos-base`.
4. `git diff main -- CMakePresets.json` is empty.
