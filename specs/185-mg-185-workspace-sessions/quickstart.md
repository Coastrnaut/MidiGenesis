# Quickstart: MG-185

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_mcp_workspace|core.mcp_standalone|mcp\.stdio"
python -I scripts/threat_check.py
```

Expected: path-like ids refused by schema, no absolute path in any tool output, cross-session ids unknown, locked/stale
transactions refused, files and file count unchanged; T04's MG-185 mitigation implemented and the checker clean.
