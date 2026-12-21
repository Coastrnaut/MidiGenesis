# Quickstart

1. Build `mg_core_tests` and `midigenesis_ws`.
2. `ctest --preset agent-ninja-release -R "cap_0514b|r6_schema_fuzz|r6_fuzz_oracle|r6_toolsafety_fuzz"` passes.

## Fail-check

Recorded in the implement step: put 100,000 back as the bound, build, run the new test, restore the file.

## Debug

Not run by this feature. CI compiles Debug and runs no test on it. To see it: `cmake --preset windows-msvc-ninja`, build
`mg_core_tests` with the Debug build preset and run the same test names.
