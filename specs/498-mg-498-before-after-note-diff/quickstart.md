# Quickstart: MG-498 Before/after note diff

```powershell
cmake --build --preset windows-msvc-release -j 16 --target note_diff_check test_candidate_diff_panel
ctest --preset windows-msvc-release -R "core.note_diff|test_candidate_diff_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16 --target note_diff_check
ctest --preset windows-msvc-core-release -R core.note_diff
```

Expected: `note_diff_check: OK` with the fixture summary "1 added, 1 removed, 4 changed, 3 unchanged, 1 locked", and
the panel test passing offscreen. See [contract](contracts/note-diff.md).
