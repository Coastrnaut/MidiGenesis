# Quickstart: MG-2366

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_mcp`
2. Test: `ctest --preset agent-ninja-release -R "^(backlog\.r8_093\.ac01|mcp\.stdio_resources)$"` (through the test token).
3. Expected: `resource_grant_check: OK` (the real list passes, the planted MG-196 list is caught) and the stdio resource
   golden passes unchanged.
