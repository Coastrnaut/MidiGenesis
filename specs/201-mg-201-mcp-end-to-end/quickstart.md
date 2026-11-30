# Quickstart: MG-201

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp.end_to_end|core.mcp_standalone"
python -I tests\scripts\mcp_end_to_end.py build\windows-msvc\Release\midigenesis_mcp.exe transcript.json
```

Expected: `mcp_end_to_end: OK (19 tool calls in 2 eras, ...)`. Manual real-client recipe: docs/mcp/end-to-end.md.
