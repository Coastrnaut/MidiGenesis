# Contract: copied notes

Added to the contract of MG-422 (copy, paste, duplicate) and MG-3777 (paste modes):

- `copyNotes` takes each note's release velocity along. `pasteEdit` in every mode, and `duplicateEdit`, give it to the new note.
- An edit that adds notes (`Create`, `PasteReplace`, `PasteInsert`) is refused with `pianoroll.create_out_of_range` when a new note's
  release velocity is outside 0 to 127.
- Not copied, as before: the note's id, its lock and its motif.
- `describe()` and every status text stay the same.
