# Quickstart: MG-3933

Build in the worktree with a build token, targets `mg_core_tests mg_qt_tests mg_studio_tests` (preset `agent-ninja-release`).

```text
ctest --preset agent-ninja-release -R "^(core\.composer_workbench|core\.workspace_plan_bridge|test_mgl_editor_support|test_composer_workbench_core|test_mgl_editor|test_composer_workbench)"
```

Expected: all pass. By hand, in the studio:

1. Load a plan of eight bars. Lock bars 5 to 8 of one track as a region.
2. Change the notes of that track in the plan and press Preview: the reason names the region lock and Apply is grey.
3. Put the track back, change another one, press Preview and Apply: the bars and the lock are still there.

Planted faults (each must make a test fail, then is taken back):

1. `compositionHasLocks` without region locks.
2. `lockSnapshot` without `bars`, and the comparison without the rule.
3. `sameMusic` with the region locks: locking bars in a song folder detaches the plan.

Messages and codes: [contracts/plan-lock-check.md](contracts/plan-lock-check.md).
