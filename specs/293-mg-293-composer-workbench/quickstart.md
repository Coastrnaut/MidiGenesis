# Quickstart: MG-293 Composer workbench

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "composer_workbench"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug
ctest --preset windows-msvc-core-debug -R "composer_workbench"   # core.composer_workbench_standalone
```

Expected: `test_composer_workbench_core` and `test_composer_workbench` pass. The GUI test runs offscreen and covers
the journey load plan → proposals → compare → revise (locked refusal, then valid) → approve → undo → redo with
fingerprint and lock-digest checks after every step (see [contracts/workbench.md](contracts/workbench.md)).

Manual: open the studio, View → Composer workbench, Plan tab → Load plan (tests/fixtures/mgl/workbench/plan.mgl),
Proposals → Generate, select, Compare, Approve, then Edit → Undo.
