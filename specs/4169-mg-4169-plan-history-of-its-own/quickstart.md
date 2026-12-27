# Quickstart: MG-4169

After the combined build (targets plan_editing_check, test_mg4169_long_plan_history, test_plan_editor_panel):

```powershell
ctest --preset agent-ninja-release -R "^(core\.plan_editing|test_mg4169_long_plan_history|test_plan_editor_panel)$"
```

Expected: all pass. Planted check: replace the eventsFor read in foldPlans by `rd.events(100000)`; the
`longWorkspaceKeepsPlans` slot and the core step fail.
