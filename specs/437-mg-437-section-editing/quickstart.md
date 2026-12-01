# Quickstart: MG-437 Section editing

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_section_edit|core.section_edit|test_section_edit_panel"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R section_edit
```

Expected: all pass. The unit test covers every operation x policy on a four-section fixture (preview == commit,
undo exact via `UndoHistory`, outside-range material identical), every lock refusal (song unchanged), the stale
refusal, meter refusal and invalid arguments. The GUI test drives the panel by keyboard: preview text, commit as one
undo step, invalidation after an unrelated edit, and accessible names.
