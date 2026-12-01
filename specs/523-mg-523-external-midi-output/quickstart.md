# Quickstart: MG-523 External MIDI output

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "midi_output|test_midi_output|test_midi_input|test_midi_recording|test_keyboard_action_map|test_accessible_naming|ux\."
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -j 16 -R midi_
```

Expected results:

- `core.midi_output_standalone` prints `midi_output_check: OK`.
- `test_midi_output` (MOCK port and MOCK clock):
  - Messages go out in schedule order. None goes out early, and none goes out more than 2 ms late.
  - Every stop path ends with the safe reset.
  - A device loss stops playback.
  - The song is unchanged.

The following check on a real device is pending with the owner and is not performed by the agent:

1. Connect a hardware synthesizer, or use a loopback MIDI port.
2. Choose it as the MIDI output.
3. Play the song on the external device.
4. Stop in the middle of a note.
5. Confirm by ear that nothing keeps sounding.
6. Repeat steps 3-5, but unplug the device during playback.
