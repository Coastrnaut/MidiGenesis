# Quickstart: MG-350 Disk failure handling

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "disk_fault" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "disk_fault"
```

Expected: `workspace_disk_fault_check: OK`; `test_workspace_disk_faults` (full, locked, permission real; I/O simulated)
and `test_studio_disk_fault` pass. See [contracts/disk-fault.md](contracts/disk-fault.md).
