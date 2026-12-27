# Quickstart: MG-4170

After the combined build (targets provider_ops_check, replay_tool_results_check, repo check tool):

```powershell
ctest --preset agent-ninja-release -R "^(core\.provider_ops|core\.mg4170_replay_tool_results|core\.r6_studio_role_run|docs\.audit_fields|test_audit|test_audit_replay)$"
```

Expected: all pass. Planted check: make version 2 ignore tool calls and results; core.mg4170_replay_tool_results and the
core.provider_ops tool steps fail. Planted check for FR-008 after a redacted answer: the patch named in plan.md; test_audit
and core.mg4170_replay_tool_results fail.
