# Quickstart: MG-182

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_mcp_protocol|core.mcp_standalone"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R core.mcp_standalone
```

Expected: every case of `tests/fixtures/mcp/version_cases.json` yields its expected outcome; the revision list in
`docs/mcp/protocol.md` equals `mg::mcp::supportedRevisions()`; `python -I scripts/threat_check.py` stays clean (no socket or
process calls in `src/mcp`). Read `docs/mcp/protocol.md` for the compatibility matrix and the Claude Desktop/Code recipe.
