# Quickstart: MG-2356

1. `cmake --preset windows-msvc-ninja` (new test file).
2. Build `mg_core_tests` through the build token (agent-ninja-release).
3. `ctest --preset agent-ninja-release -R "^backlog\.mg2356\.ac0[123]$"`: three passes, each with one planted fault caught.
4. Existing notice tests stay green: `ctest -R "mg591|mg2355|privacy_summary"`.
