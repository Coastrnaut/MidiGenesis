# Quickstart: MG-397

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_header|test_project_header" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_header
```

Expected: both pass. Manual (optional, owner): `midigenesis_studio --shell=studio2` shows the header row above the
workspace tabs.
