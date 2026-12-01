# Quickstart: MG-413 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_focus_check: OK` (randomized gestures leave inactive tracks byte-identical; refusals typed;
clamping; one edit per gesture); `test_layered_roll_focus` passes (one document change per drag, exact undo, Escape
no change, context click refused with message, Delete one step).
