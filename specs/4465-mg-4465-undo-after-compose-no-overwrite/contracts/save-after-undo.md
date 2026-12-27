# Contract: Save after Undo across a composer session's first approval (MG-4465)

| Step | File of the song shown after it |
|------|------|
| approval of a session from a brief | none (MG-4457) |
| Save As new.mgproj | new.mgproj |
| edit, Undo, Redo after the approval | new.mgproj |
| Undo past the approval | none: Save asks, no name suggested |
| Redo past it again | none: Save asks |
| Save As after that | the chosen file |
