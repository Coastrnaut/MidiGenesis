# Quickstart: MG-184

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "mcp\.stdio|test_mcp_server|core.mcp_standalone"
Get-Content tests/fixtures/mcp/interop/modern_2026-07-28.in.jsonl | .\build\windows-msvc\Debug\midigenesis_mcp.exe --verbose
```

Expected: responses on stdout (one JSON object per line), `midigenesis_mcp info:/debug:` lines on stderr, exit code 0.
