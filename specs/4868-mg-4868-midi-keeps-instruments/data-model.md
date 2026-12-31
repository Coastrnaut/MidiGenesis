# Data model: MG-4868

**FileSounds** (in the import report, not stored)

| Field | Meaning |
|---|---|
| `named` | a track of the file has a program change |
| `parts` | for a part without its own program at tick 0: its id and the opening sound of its channel and port, or -1 when there is none and the part has a late program |

**Stored song**: no new field. `preview.sound.<part id>` = the part's program says "the MIDI file names none for it at tick 0" (MG-3552).
`sourcePort` and `sourceChannel` of a part (MG-3591) say from which port it came; a part whose channel differs from `sourceChannel` counts as
moved by the person.
