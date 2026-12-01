# Quickstart: MG-472 Agent findings view

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.agent_findings|test_agent_findings_panel" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.agent_findings
```

Expected: `agent_findings_check: OK` and the panel test passing. See [contracts/agent-findings.md](contracts/agent-findings.md)
and [data-model.md](data-model.md).
