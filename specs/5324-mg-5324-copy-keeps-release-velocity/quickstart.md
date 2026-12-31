# Quickstart: MG-5324

After a Release build, from the repository root:

```text
ctest --preset agent-ninja-release -R "release_velocity|clipboard|paste_modes|pianoroll_create|private_marks_edits|studio_edit|section_edit"
```

Expected: all pass. `core.release_velocity_round_trip` and the window test `test_layered_roll_clipboard` fail on the code before the
repair, at the first duplicated note.

By hand: open a MIDI file whose notes have release velocities, select notes in the piano roll, press Ctrl+D, and export the song. The
note-offs of the copies carry the values of the originals.
