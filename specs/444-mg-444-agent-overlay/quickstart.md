# Quickstart: MG-444 Agent overlay

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.agent_overlay|test_agent_overlay_panel|composer|workbench|workspace"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R agent_overlay
```

Expected: all pass; `core.agent_overlay` prints `agent_overlay_check: OK`.
