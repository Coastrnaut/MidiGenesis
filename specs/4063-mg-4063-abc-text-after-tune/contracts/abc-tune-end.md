# Contract: where an imported ABC tune ends (MG-4063)

Adds to the MG-1600 import contract (specs/1600-mg-1600-song-import-musician-create-cap-0220/contracts/import.md, gated,
not edited).

- A tune ends at the first line after `K:` that holds nothing but spaces, tabs or a carriage return, or at the end of the file.
- After that line nothing is read as music or as a field. Each non-empty line other than a `%` comment line or a `%%`
  formatting line is left out and counted; the import prints the note
  `mgl.import.left_out: <n> line(s) of text after the tune left out, first in line <L>`.
- An `X:` line after the end is refused: "a second tune starts here; import one tune per file", with its line. Nothing is
  written.
- A comment-only line inside the tune does not end it.
- A tune that ends before any note is refused: "the tune has no notes", naming the empty line that ended the tune, or the last line when the file ends there.
- Imports with no text after the tune are unchanged.
