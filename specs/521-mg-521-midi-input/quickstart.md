# Quickstart: MG-521 MIDI input

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "midi_live|test_midi_input|test_keyboard_action_map|test_accessible_naming|test_focus_traversal|ux\."
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -j 16 -R midi_live
```

Expected results:

- `core.midi_live_standalone` prints `midi_live_check: OK`.
- `test_midi_input` (MOCK):
  - No device is open at startup.
  - Choosing a device and choosing None both work.
  - Messages are delivered in order with their timestamps, including messages from another thread.
  - Nothing is delivered after None or after the device is lost.
  - An unplug changes the state to Lost and opens no other device.
  - Busy and missing devices give clear reasons.
  - Receiving messages leaves the song, the undo stack and the revision unchanged.
  - The dialog's controls are named.
- `winmmEnumerationSmoke` (API-ENUMERATION) lists the real devices, of which there may be none, and opens none.

Actual-device check (owner, optional, not performed by the agent):
1. Connect a MIDI keyboard.
2. Open Transport > MIDI devices... and choose the keyboard.
3. Play some keys. The activity label shows each note, and the song does not change.
4. Unplug the keyboard. The status reads "disconnected".
