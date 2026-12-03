# Quickstart: MG-622 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.melody_guards|mcp\.tool_catalog_current|mcp\.stdio|core\.mcp_standalone|unit\.mcp_evolution|McpEvolution" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core\.melody_guards|core\.mcp_standalone" -j 16
# full cookbook-style lead sweep (evidence, minutes):
build\windows-msvc\Release\mg_core_tests.exe melody_guard_sweep
```

Expected: `melody_guards_check: OK`; sweep prints per genre the top lead with guards on (entropy >= 0.5) and off.
