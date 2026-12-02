# Quickstart: validate MG-597

```powershell
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -j 6 -R "test_panels_tab|test_studio_pages|core\.shell_pages|test_shell_parity|test_keyboard_(journey|action_map)|test_accessibility_gate|test_workspace_switcher|^(governance|docs|ux)\."
python -I scripts/ia_catalogue_check.py
```

Expected: all pass; the checker reports `area:studioPanelsTabs` reachable. Manual (optional): start the studio, press
Ctrl+Tab, pick a panel, press Ctrl+Tab again; the panel's dock says it is open in the Panels tab.
