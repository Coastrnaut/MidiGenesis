# Quickstart: MG-199

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_mcp_fuzz|test_mcp_quotas|core.mcp_standalone|mcp.stdio"
```

Expected: `test_mcp_fuzz` reports every registered tool fuzzed (48 sets each, seed 199) with 0 crashes, 0 untyped errors, 0
oversized results; the adversarial fixture lines all match; `test_mcp_quotas` refuses exactly at the burst and total.
