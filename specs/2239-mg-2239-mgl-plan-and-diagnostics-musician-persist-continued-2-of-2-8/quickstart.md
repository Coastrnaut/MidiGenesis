# Quickstart: MG-2239 AC-1

1. Build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0598\.ac01_minimal_conflict_set$"` and the melody regressions.
3. Expect: planted clashes give the expected sets; every single loosening of a set is feasible; the every-constraint planted reporter is caught.
