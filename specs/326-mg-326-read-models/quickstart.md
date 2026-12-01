# Quickstart: MG-326 Read models

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.workspace_read_model_standalone|test_workspace_writer" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.workspace_read_model_standalone
```

Expected: "workspace_read_model_check: OK" and all QtTest functions pass. Contract: contracts/read-model.md.
