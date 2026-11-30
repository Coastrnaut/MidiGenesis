# Quickstart: MG-321 Content-addressed storage

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target workspace_blob_core_check
ctest --preset windows-msvc-release -R core.workspace_blob_standalone      # "workspace_blob_check: OK"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R core.workspace_blob_standalone
```

Contract: contracts/blob-store.md.
