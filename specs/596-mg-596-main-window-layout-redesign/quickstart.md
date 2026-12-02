# Quickstart: validate MG-596

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -j 6 -R "core\.shell_(pages|layout|consolidation|responsive)|test_studio_pages|test_workspace_switcher|test_professional_mode|test_simple_mode|test_shell_parity|test_keyboard_(journey|action_map)|test_accessibility_gate|^(governance|docs|ux)\."
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R "core\.shell_"
python -I scripts/ia_catalogue_check.py
```

Expected: all pass; the checker line reports 0 orphans, 0 defects and the reachable count; `test_studio_pages` shows
every page x level layout matching data-model.md and primary items reached without the View menu.
Manual (optional): `midigenesis_studio` (default shell), Ctrl+1..Ctrl+5; `--shell=classic` shows the classic window.
