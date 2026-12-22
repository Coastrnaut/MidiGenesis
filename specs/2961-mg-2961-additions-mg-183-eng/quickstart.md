# Quickstart: MG-2961

1. Build `mg_core_tests` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_2961\."`: 3 tests pass with the OK lines of
   [contracts/registry-refusals.md](contracts/registry-refusals.md).
3. Regression: `ctest -R "^(test_mcp_registry|core\.mcp_song_workspace_standalone|mcp\.r6_promote_merge|core\.role_toolsets_doc)$"`
   still pass; role-toolsets.md and the MCP export unchanged.
