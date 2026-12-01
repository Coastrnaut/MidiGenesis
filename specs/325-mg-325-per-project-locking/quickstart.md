# Quickstart: MG-325 Per-project locking

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_workspace_lock|governance.workspace_access" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16   # adapter absent, core builds
```

Expected: all QtTest functions pass (second process read-only, handoff after release, crashed holder diagnosed).
Contract: contracts/project-lock.md.
