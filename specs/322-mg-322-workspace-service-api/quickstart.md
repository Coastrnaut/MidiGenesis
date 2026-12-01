# Quickstart: MG-322 Workspace service API

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.workspace_service_standalone|governance.workspace_access" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.workspace_service_standalone
```

Expected: "workspace_service_check: OK", "workspace_access_check: OK", and the negative fixture run fails (WILL_FAIL).
Contract: contracts/service-api.md.
