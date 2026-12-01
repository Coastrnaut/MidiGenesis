# Quickstart: MG-443 Region locks

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.region_locks|test_region_lock_panel|core.arrangement_templates|core.section_edit|workspace|envelope|state"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "region_locks|workspace|envelope"
```

Expected: all pass; `core.region_locks` prints `region_locks_check: OK`; existing workspace/envelope fixture hashes
unchanged (regression tests pass unchanged).
