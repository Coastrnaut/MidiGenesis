# Quickstart: MG-1888

```text
cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "evaluation.calibration_degenerate_bands|core.mcp_usability_standalone|calibration"
```

Expected: per style, degenerate counts printed for v1 and the richer set, the richer one lower in every style; every
degenerate band flagged with the advisory fit; the MCP check passes with counts from the richer set.

Measured 2026-12-19 on this branch (registry at that commit): common_practice 52 of 110 -> 19 of 113 degenerate,
electronic 35 of 113 -> 26 of 114, pop_rock 42 of 112 -> 28 of 116; 1314 flagged degenerate readings (all advisory),
4860 calibrated readings. (The acceptance's 35/94, 43/95, 25/95 were counted on an older registry.)
