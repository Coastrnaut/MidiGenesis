# Research: MG-5324

## D1 Where the value is lost

- **Finding**: `ClipNote` and `NewNote` have no field for it, so `copyNotes` cannot take it and `pasteEdit` cannot pass it on. The
  window's Ctrl+C, Ctrl+V, Ctrl+Shift+V and Ctrl+D all use these functions. Section duplicate copies the whole note and is right.
- **Decision**: one field in each struct.
- **Alternatives**: put a whole `Note` into the clipboard. Rejected: its id, lock and motif must not be copied by a paste, and every
  caller would have to clear them.

## D2 The field's place and its value for "none"

- **Decision**: last in the struct, 0 for "none", as in `Note`. Existing code that lists the first values stays valid.

## D3 "Older clipboard content"

- **Finding**: copied notes live only in memory. They are never written to a file or to the system clipboard, so there is no old
  content on a disk. What exists is a caller that fills a `ClipNote` without the new field.
- **Decision**: that gives 0, "none". A test builds such content.

## D4 Refusing a wrong value

- **Decision**: a value outside 0 to 127 refuses the edit with the code already used for a wrong velocity. Without it, the song would
  hold a value that opening refuses (`schema.note`), and the saved song could not be opened.

## D5 Ruling 526 and MG-3556

- **Decision**: an amendment in the folder of MG-3556 corrects its clarification. Its gated files stay as they are.
