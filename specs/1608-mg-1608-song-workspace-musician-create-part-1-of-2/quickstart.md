# Quickstart: Apply exactly what was previewed

Build `mg_core_tests` (agent-ninja-release) and run `ctest --preset agent-ninja-release -R ac01_apply_equals_preview`.
Expected: the test passes; it checks equal notes after apply for several strategies and seeds, a refused preview that would
be cut at the region end, a stale apply, and that dismiss writes no version, decision or event.
