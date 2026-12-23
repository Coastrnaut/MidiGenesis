# Quickstart: MG-2502

1. Build `mg_core_tests` (and the MCP stdio test inputs) through the build token.
2. `ctest -R "^backlog\.r8_229\.ac01$"` passes; `MG2502_PLANT=ac01` build fails it.
3. MCP catalogue test passes after the regenerated `evaluate.diagnose` hash; existing `test_mcp_evaluation` diagnose cases unchanged.
