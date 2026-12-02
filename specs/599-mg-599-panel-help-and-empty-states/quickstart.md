# Quickstart: MG-599 Panel help and empty states

```powershell
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -R "test_panel_help|test_dock_consolidation|test_responsive_layout|test_composer_workbench|test_generator_browser|test_mgl_editor|test_palette_catalogue|test_command_palette" -j 6
cmake --build --preset windows-msvc-core-release -j 6
```

Expected: `test_panel_help` prints `panel help <shell>: N docks with help, 0 without, 0 differences, T tabs checked`
for both shells and passes; the existing suites pass.

Manual (owner, optional): open any panel; its first line names it and says what it is for; with no song, Approvals
says why it is empty and offers "New song...".
