# Quickstart: MG-320 Canonical revision envelope

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target workspace_envelope_core_check
ctest --preset windows-msvc-release -R "core.workspace_envelope_standalone|governance.workspace_envelope_oracle|orch|state"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R "core.workspace_envelope_standalone|core.standalone"
```

Expected: `workspace_envelope_check: OK` (prints the golden envelope hash) and `workspace_envelope_oracle: OK`
(hashlib verified every component). Contract: contracts/envelope-api.md.
