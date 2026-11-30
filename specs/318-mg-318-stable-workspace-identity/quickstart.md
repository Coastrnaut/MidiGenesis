# Quickstart: MG-318 Stable workspace identity

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target workspace_identity_core_check
ctest --preset windows-msvc-release -R core.workspace_identity_standalone   # "workspace_identity_check: OK"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R core.workspace_identity_standalone
```

The check covers: format/parse round trips, the malformed-input table, kind separation, 8x25,000 concurrent mints,
clock stall/backwards monotonicity, random failure, UTC round trips and refusals, rename, JSON round trip and v1
project export/import of the stamped project ID.
