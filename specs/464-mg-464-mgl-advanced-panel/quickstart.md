# Quickstart: MG-464 MGL advanced panel

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.mgl_compile_guard|test_mgl_advanced_panel|test_mgl_workspace|test_mgl_editor"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.mgl_compile_guard
```

Expected: `mgl_compile_guard_check: OK` (decision table); `test_mgl_advanced_panel` passes (refused-then-confirmed compile
over hand edits, undo exact, attached compile one-step, draft restored, professional Compose shows the MGL panel with
named controls); MG-162/MG-328 suites unchanged.
