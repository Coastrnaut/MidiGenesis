# Quickstart: MG-432 Timeline hierarchy

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.timeline_" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.timeline_" -j 16
```

Expected: `timeline_hierarchy_check: OK` (oracle equality, byte-identical song, staleness, plan statuses, refusals,
160-bar/100k-note build time printed) and `timeline readonly: OK`.
See [contracts/hierarchy-contract.md](contracts/hierarchy-contract.md) and [data-model.md](data-model.md).
