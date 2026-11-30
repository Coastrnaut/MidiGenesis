# Quickstart: MG-183

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_mcp_registry|core.mcp_standalone"
python -I scripts/threat_check.py
```

Expected: the built-in export validates against `docs/mcp/tool-registry.schema.json`; every case in
`tests/fixtures/mcp/registry_cases.json` is refused with its expected code or issue path; `mgl.validate` / `mgl.format` return
output conforming to their output schemas; threat T03's MG-183 mitigation is implemented and the checker is clean.
