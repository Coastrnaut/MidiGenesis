# Quickstart: MG-319 Workspace schema

```powershell
python -I tests/scripts/test_workspace_schema.py              # "workspace_schema_oracle: OK"
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release --target workspace_schema_core_check
ctest --preset windows-msvc-release -R "core.workspace_schema_standalone|governance.workspace_schema_oracle"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R core.workspace_schema_standalone
```

Contract: contracts/schema.md; tables: data-model.md.
