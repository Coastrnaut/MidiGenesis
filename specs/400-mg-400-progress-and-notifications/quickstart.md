# Quickstart: MG-400

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_notifications|test_notifications" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_notifications
```

Expected: all pass. Manual (optional, owner): `midigenesis_studio --shell=studio2`, compose a song; a notice appears in
View > Panels > Notifications and no dialog opens.
