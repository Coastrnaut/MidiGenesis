# Quickstart: MG-393

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_switcher|test_workspace_switcher|test_keyboard_action_map|test_shell_presentation|^test_studio$" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_switcher
build\windows-msvc\src\gui\Release\midigenesis_studio.exe --shell=studio2   # optional manual look (owner)
```

Expected: `shell_switcher_check: OK (125 switch pairs)`; the Qt suites pass. See [contract](contracts/switcher-contract.md).
