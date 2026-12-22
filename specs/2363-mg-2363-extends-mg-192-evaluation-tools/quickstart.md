# Quickstart: MG-2363

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_mcp
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "backlog\.r8_090|test_mcp_evaluation|core\.mcp_usability_standalone|mcp\.stdio_|mcp_catalog"
```

Expected: all pass; ac02 prints six `route ...: unknown-value ok, aesthetic ok` lines. Contract:
[contracts/diagnose-exempt.md](contracts/diagnose-exempt.md).
