# Quickstart: MG-1955

Build: `... build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests`
Run: `ctest --preset agent-ninja-release -R "^mcp\.role_tools_draft_snapshot$|role_tools|content_scope|toolsafety" -j 8 --timeout 900`
Expected: `role_tools_draft_snapshot_check: OK`, with `planted core route reads main: caught` and
`planted workspace route reads main: caught`. See [contracts/role-tool-binding.md](contracts/role-tool-binding.md).
