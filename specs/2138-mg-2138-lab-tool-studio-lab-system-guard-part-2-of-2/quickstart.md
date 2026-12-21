# Quickstart

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0512\."`: four tests pass.
3. `ctest --preset agent-ninja-release -R "^catalog\.(discovery_lab|lab_)|^backlog\.cap_0510b"` passes.

## Fail-check

Recorded in the implement step, one per criterion.
