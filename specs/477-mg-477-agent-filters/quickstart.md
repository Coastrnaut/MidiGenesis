# Quickstart: MG-477 Agent filters

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.agent_filters|test_agent_filters_panel"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.agent_filters
```

Expected: `agent_filters_check: OK` with the oracle comparison counts and the 512-record timing printed; the panel test
passes. See [contracts/agent-filters.md](contracts/agent-filters.md) and [data-model.md](data-model.md).
