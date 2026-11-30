# Quickstart: MG-198

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp.print_config|test_mcp_host_config|core.mcp_standalone"
build\windows-msvc\src\Release\midigenesis_mcp.exe --print-config all --exe "C:\Users\you\AppData\Local\MidiGenesis\mcp\midigenesis_mcp.exe" --root "C:\Users\you\Music\Midi Genesis" --grant candidate.write
```

Expected: exit 0; stdout holds the `claude mcp add` command, a `.mcp.json` document and a Desktop document (both valid JSON) and the
underscored allow-list; no file is written. Manual host check: docs/mcp/host-configuration.md.
