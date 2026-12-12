# Quickstart: MG-1227

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Run `ctest --preset agent-ninja-release -R "^ai\.content_scope$"`: expects `content_scope_check: OK`
   (recording mock: no withheld tool in any request under statistics only; guesses answered alike; scripted `song.notes` call refused with
   `tool.unknown` and 0 executed handlers; summary golden; default lists unchanged; CLI `--content-scope`).
3. Regression: `ctest -R "core\.(role_tools|privacy_summary|role_tool_use|r6_studio_role_run)"` unchanged.
