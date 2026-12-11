# Contract: gate core test step (MG-1201)

## Step command (default, windows-msvc family)
`ctest --preset windows-msvc-core-release --repeat until-pass:2 -j 24 -R ^(core|unit|regression|policy|perf)\.`
- With GATE_TEST_REGEX=<rx>: `-R <rx>` replaces the core filter.
- With a waiver whose test is in the step's (filtered) inventory: `-E ^<name>$` appended as before.

## Before the step
- Writes core-test-release-inventory.txt and core-test-release-dropped.txt.
- A dropped name missing from a non-empty test-release listing: the step log gets
  `gate: core step: dropped test <name> is not in the test-release inventory`, the step fails with exit 1, no test runs.
- Empty test-release listing: log line `gate: core step: test-release inventory not available; Release cross-check not run`.

## Check script tests/governance/gate_core_step/dropped_list.cmake
- `-DMODE=release -DLIST=<tsv> -DGATE=<gate.cmake> -DCTEST=<ctest> -DBUILD_DIR=<dir> -DCONFIG=<cfg>`: prints
  `gate_core_step: OK (<n> dropped)` or `gate_core_step: FAIL <reason>` lines and exits non-zero.
- `-DMODE=core ...`: same inputs; compares the build's core inventory less the filter with the list.
- `-DMODE=selftest -DPLANTED=<dir> -DGATE=<gate.cmake>`: runs every planted case (inventory files instead of ctest);
  prints `gate_core_step selftest: OK (<n> cases)`.
- Planted cases may pass `INVENTORY_FILE` (sorted names) instead of CTEST/BUILD_DIR.
