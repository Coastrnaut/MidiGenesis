# Quickstart: MG-3532 validation

1. Configure (`cmake --preset windows-msvc-ninja`) so docs.failure_paths is registered.
2. `ctest --preset agent-ninja-release -R "^docs\.failure_paths$" -V`: passes; the last line is
   `failure_paths: OK ...; 4 planted cases rejected`.
3. `ctest -R "^build\.tiers$"`: passes (the test is on the gate docs list).
4. Product guards: `ctest --preset agent-ninja-product` (tests/ and CMake files changed).

## Result

(filled in after implement)
