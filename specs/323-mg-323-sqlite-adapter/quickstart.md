# Quickstart: MG-323 SQLite adapter

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_workspace_sqlite|workspace_sqlite_oracle|governance.workspace_access" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16   # adapter absent, core builds
ctest --preset windows-msvc-core-debug -R "core.workspace_" -j 16
```

Expected: all QtTest functions pass; "workspace_sqlite_oracle: OK"; "workspace_access_check: OK".
Contract: contracts/sqlite-store.md.
