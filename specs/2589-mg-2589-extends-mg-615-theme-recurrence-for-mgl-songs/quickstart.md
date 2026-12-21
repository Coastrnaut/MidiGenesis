# Quickstart: MG-2589

1. Build: `cmake --build --preset agent-ninja-release --target mg_core_tests` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^(backlog\.r8_316\.ac01|core\.theme_check)$"`.
3. Expect: song A (four statements in one of four sections) reports 3 within-section repeats and 0 returns; song B (one
   statement per section) reports 0 repeats and 3 returns, share 1; the existing theme check test still passes.
