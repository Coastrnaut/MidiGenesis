# Quickstart: MG-3026

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "^(backlog\.cap_3026\..*|core\.context_section_routes|core\.mcp_standalone|mcp\..*stdio.*)$" -j 8
```
Expected: all pass. Over MCP: call generator.preview with the arguments of a generator.apply call and read active_parameters and families; then apply and compare the totals.
