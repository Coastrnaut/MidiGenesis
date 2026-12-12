# Quickstart: MG-1071

1. Build `agent-ninja-release` through the build token (MG-1070 in the branch).
2. ctest through the test token `-R "^core\.(motif_import|mgl_fold)|mcp_melody|mgl|diagnostic"` - expect
   `motif_import_check: OK`, `mgl_fold_check: OK`, MCP melody tests passing and MGL fixtures unchanged.
3. AC06 listening stays manual: the pair under the test's build folder can be given to the owner; no rating is
   recorded by software.
