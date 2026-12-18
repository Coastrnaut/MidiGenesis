# Contract: release velocity

- Reading a MIDI file with the keep option: a note ended by a note-off (status 0x80) whose value v is not 0 and not 64 has release velocity v; the import report's release-velocity count and the `import.release_velocity` line count only notes not kept.
- Reading without it (every other reader): as before; the count names every such note.
- Writing a MIDI file: each note-off carries the note's release velocity, or 64 when it has none.
- Saving a song: the note's stored array has a ninth value only when it has a release velocity; opening restores it.
- Edits that keep a note keep the value; new notes have none.
