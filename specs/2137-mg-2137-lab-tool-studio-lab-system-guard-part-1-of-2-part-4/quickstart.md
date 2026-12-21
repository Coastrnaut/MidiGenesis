# Quickstart

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0511d\.ac01"` passes.

## Fail-check

Recorded in the implement step: rename `ranking` in the output of `lab rank` (src/cli/studio/studio_lab.cpp), build, run the
test, restore the file.
