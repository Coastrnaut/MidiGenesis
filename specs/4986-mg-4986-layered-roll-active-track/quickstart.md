# Quickstart: MG-4986

Only once the lead names a slot.

1. Build `mg_studio_tests` through the build token (`-j 5`).
2. `ctest -R test_mg4986_front_roll_track` through the test token (`-DPOOL=test` before `-P`), offscreen, `--timeout 900`:
   4 cases pass.
3. Each plant mg-4986-plant-0N: apply, its case fails naming that command's track; revert, green.
4. Area GUI tests and `ctest --preset agent-ninja-product`.
