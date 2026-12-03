# Quickstart: MGL plan lint

Prerequisites: Release build (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`).

1. `build/windows-msvc/bin/Release/midigenesis.exe mgl validate tests/fixtures/mgl/lint/p0/r0_01_ignition.mgl --lint`
   prints two `lint.range.role_gate` errors (BASS, ARP) and exits 5.
2. Same on `tests/fixtures/mgl/lint/p0/final_01_ignition.mgl` prints `lint ... errors=0 warnings=0`, exit 0.
3. `ctest --preset windows-msvc-release -R "core.mgl_lint|cli.mgl_lint|mcp"`: rule fixtures, pilot fixtures and MCP.
4. Core-only: `ctest --preset windows-msvc-core-release -R core.mgl_lint`.
