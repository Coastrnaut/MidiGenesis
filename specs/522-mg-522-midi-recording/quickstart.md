# Quickstart: MG-522 MIDI recording

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "midi_recording|test_midi_recording|test_midi_input|test_keyboard_action_map|test_accessible_naming|test_focus_traversal|ux\."
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -j 16 -R midi_
```

Expected results:

- `core.midi_recording_standalone` prints `midi_recording_check: OK`.
- `test_midi_recording` (MOCK input) covers:
  - arm and start refusals;
  - timing as in the oracle;
  - the preview does not change the song;
  - Keep adds one step, and undo is byte-exact;
  - locked material is never changed;
  - in workspace mode, one version per take.

Actual-device check (owner-pending, not performed by the agent):
1. Choose a keyboard in Transport > MIDI devices.
2. Arm a track and record a few notes.
3. Keep the take, then undo.
