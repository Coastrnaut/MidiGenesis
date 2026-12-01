# Quickstart: MG-452 Plan editing

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.plan_editing|test_plan_editor_panel"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.plan_editing
```

Expected: `plan_editing_check: OK`; the panel suite passes offscreen. See [contracts/plan-editing.md](contracts/plan-editing.md)
and [data-model.md](data-model.md).
