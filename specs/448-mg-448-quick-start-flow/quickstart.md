# Quickstart: MG-448

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.composer_quickstart|test_quick_start_wizard|core.composer_brief|test_brief_panel"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R core.composer_
```

Expected: the wizard test shows the workspace folder, database and both drafts present when planning is requested,
no folder after any cancel before creation, and the same values after reopening. See [contracts/quickstart.md](contracts/quickstart.md).
