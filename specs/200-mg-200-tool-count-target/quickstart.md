# Quickstart: MG-200

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_mcp_catalog|mcp.tool_catalog_current|core.mcp_standalone|test_mcp_generators"
build\windows-msvc\Release\midigenesis_mcp.exe --print-catalog > docs\mcp\tool-catalog.md   # refresh after registry changes
```

Expected: 0 aliases; tool contracts and strategies reported separately; target met by >= 100 discoverable, callable generator
strategies.
