# Quickstart

1. Build `mg_core_tests` and `midigenesis_ws`.
2. `ctest --preset agent-ninja-release -R "cap_0514b|r6_schema_fuzz|r6_fuzz_oracle|r6_toolsafety_fuzz"` passes.

## Fail-check

Release build, 2026-12-21. With 100,000 back as the bound the new test ended with a segmentation fault (stack overflow). With the
bound restored it passes. The first bound, 128, failed `governance.r6_fuzz_oracle_selftest` on its case text.deep_ok (300 levels).

## Debug

The acceptance needs it, and the lead runs it: this feature runs Release only and CI runs no test on Debug. Steps:
`cmake --preset windows-msvc-ninja`, build
`mg_core_tests` and `midigenesis_ws` with the Debug build preset and run the same test names.
