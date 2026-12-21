# Quickstart

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0511d\.ac01"` passes.

## Fail-check

Release build, 2026-12-21. With `defaulted` of `lab arm` renamed to `defaults` in src/evolution/lab_commands.cpp the test failed with
"arm defaulted: missing or renamed (read by tools/evidence/entries/e63.cpp)". With the file restored it passes.
