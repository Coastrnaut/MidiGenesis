# Quickstart: MG-162 MGL studio editor

```powershell
cmake --build --preset windows-msvc-debug --target test_mgl_editor_support test_mgl_editor test_studio mgl_core_check
ctest --preset windows-msvc-debug -R "test_mgl_editor|test_studio|core.mgl_standalone"
```

Expected: all pass. `test_mgl_editor` types valid and invalid plans (offscreen), checks diagnostics, format, preview, apply →
undo → redo with exact composition comparison and the lock/stale/invalid refusals. Manual: start `midigenesis_studio`, open the
"MGL plan" dock, paste `tests/fixtures/mgl/compile/reference.mgl`, Preview, Apply, Edit > Undo. Contract: [contracts/editor.md](contracts/editor.md).
