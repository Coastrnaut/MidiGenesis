# Quickstart: MG-598 Command palette

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -R "core.shell_palette|test_palette_catalogue|test_command_palette" -j 6
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R core.shell_palette
```

Expected: `shell_palette_catalogue_check: OK`; `test_palette_catalogue` passes in both shells and prints
`palette catalogue <shell>: N entries, 0 missing, 0 description differences, U uncatalogued`.

Manual (owner, optional): start the studio, press Ctrl+K, type "approvals", Enter: the AI composer opens on Approvals.
Type "undo" with nothing to undo: the row says unavailable with the reason.
