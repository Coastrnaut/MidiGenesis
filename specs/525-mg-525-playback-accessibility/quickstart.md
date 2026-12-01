# Quickstart: MG-525 Playback accessibility

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "playback_accessibility|test_keyboard_action_map|test_accessible_naming|test_focus_traversal|test_studio$|ux\."
```

Expected: `test_playback_accessibility` passes. It checks the following:

- The bar steps follow the oracle.
- Playback keeps playing after a bar step.
- The status reads as plain words, its accessible name and description are set, and it never takes focus.
- Focus is unchanged after 3 s of playback updates.
- Announcements are throttled.
- Announce position makes exactly one announcement.

Owner check (optional; the agent did not perform it):

1. With NVDA or Narrator running, play the song.
2. Press `]` and listen to the status.
3. Press Ctrl+Shift+Space.
4. Confirm that focus stayed where it was.
