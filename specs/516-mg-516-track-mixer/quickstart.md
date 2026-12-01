# Quickstart: MG-516

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "mixer|^ux\.|transport|^test_studio$|test_export|^regression\."
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.mixer
```

Expected results:
- The 64-combination truth table passes, and the solo render equals the mute render.
- The exported MIDI carries CC7 and CC10 values, and preview-only values leave both the export and the project JSON unchanged.
- There is one undo step per song edit and none per preview edit.
- Existing renders and regression outputs are unchanged.
