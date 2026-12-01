# Quickstart: MG-403

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_icons|core.shell_theme|test_theme_tokens|docs.artwork|test_contrast_audit|test_noncolor_cues|test_track_manager_panel|test_timeline_view|test_global_transport|test_project_header|test_keyboard_action_map" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core.shell_icons|core.shell_theme"
```

Expected: `shell_icons_check: OK (16 icons, 120 distinct pairs)`, `shell_theme_check: OK`; Qt suite passes at scale 1
and 2. See the [contract](contracts/theme-contract.md).
