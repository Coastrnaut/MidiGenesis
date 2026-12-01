# Quickstart: MG-524 Export assistant

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "export_assistant|production|test_keyboard_action_map|test_accessible_naming|ux\."
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -j 16 -R export_assistant
```

Expected results:

- `core.export_assistant_standalone` prints `export_assistant_check: OK`. This check covers:
  - the plan;
  - byte identity with `exportProductionMidi`;
  - declined and confirmed overwrites;
  - unrelated files surviving the export;
  - staging cleanup;
  - WAV validity.
- `test_export_assistant` passes. The dialog uses the confirmation hook, Cancel writes nothing, and the song is unchanged.

Owner check (optional, not performed by the agent):

1. Import the exported folder into a DAW.
2. Compare it with the DAW import checklist.
3. Listen to the WAV previews.
