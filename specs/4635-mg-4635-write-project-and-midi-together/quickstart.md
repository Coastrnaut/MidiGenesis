# Quickstart: MG-4635

Only once the lead names a slot, and after MG-4870 is on this branch.

1. Build `midigenesis` and `mg_core_tests` through the build token (`-j 5`).
2. `ctest -R "cli.write_order_mg4635|cli.mgl_pair_together"` through the test token, `--timeout 900`.
3. Each plant: apply, its case red; revert, green.
