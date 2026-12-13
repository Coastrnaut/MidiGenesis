# Contract: Rebuilding the song library keeps a damaged list

`midigenesis_ws library rebuild --index FILE --root FOLDER [--root FOLDER ...] [--json]`

- A damaged FILE: text `the damaged library file was kept as NAME`, JSON `keptCopy` (empty when there was no damage).
- A rebuild that kept a copy ends with exit 0, as any other rebuild.
- The copy is made, but FILE cannot be written: exit 3, `ws.cli.io`, and the sentence names the copy.
- The copy cannot be written: exit 3, `ws.library.keep_failed`, FILE unchanged.
