# Quickstart: MG-1888

```text
cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "evaluation.calibration_degenerate_bands|core.mcp_usability_standalone|calibration"
```

Expected: per style, degenerate counts printed for v1 and the richer set, the richer one lower in every style; every
degenerate band flagged with the advisory fit; the MCP check passes with counts from the richer set.
