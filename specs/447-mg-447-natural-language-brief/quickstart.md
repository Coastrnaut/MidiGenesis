# Quickstart: MG-447

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.composer_brief|test_brief_panel"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.composer_brief
```

Expected: both suites pass; the panel test reports 0 plan requests while typing and an identical stored draft at the
moment of the request. See [contracts/brief.md](contracts/brief.md).
