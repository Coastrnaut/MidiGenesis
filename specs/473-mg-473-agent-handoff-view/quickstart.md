# Quickstart: MG-473 Agent handoff view

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.agent_handoff|test_agent_handoff_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.agent_handoff
```

Expected: `agent_handoff_check: OK`. See [contracts/agent-handoff.md](contracts/agent-handoff.md) and [data-model.md](data-model.md).
