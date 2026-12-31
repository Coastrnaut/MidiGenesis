# Quickstart (MG-4854)

Targets: `mg_core_tests`, `mg_studio_tests`. Tests, offscreen:

```text
ctest --preset agent-ninja-release -R "^(core\.provider_handoff|core\.run_policy|test_provider_handoff_dialog|test_run_policy_panel)$"
```

Expected: with a failure planted at each step, the reopened song has the old providers, no approval, the old mode, no new policy, and the
plan still waits. The windows show "Nothing was handed off: ..." and "Not applied: ..." after the refresh.
