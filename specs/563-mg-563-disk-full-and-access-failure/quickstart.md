# Quickstart: MG-563

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "fault_autosave_uncertain|test_fault_disk_access|disk_fault|autosave|checkpoint" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "fault_autosave_uncertain|autosave|disk_fault"
```

Expected: all pass; `test_fault_disk_access` prints one `MG-563` line per fault family with counts of injection points,
false-saved (0), confirmed retries and the real/simulated label. See [contract](contracts/autosave-confirmation.md).
