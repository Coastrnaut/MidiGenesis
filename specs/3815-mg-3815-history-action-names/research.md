# Research: MG-3815

## R1 Which keys

- **Decision**: Ctrl+Alt+R for Restore version.
- **Rationale**: Switch branch (Ctrl+Alt+B) and Search history (Ctrl+Alt+H) use the same pattern with their first letter.
  A search over src, tests, resources and tools finds no other use of Ctrl+Alt+R; the key map refuses duplicates.
- **Alternatives considered**: Ctrl+Shift+Z is Redo on some platforms; Ctrl+Alt+Z is the piano roll's track undo.

## R2 Rename Undo or not

- **Decision**: Keep "Undo" and "Redo"; add a one-line description to each.
- **Rationale**: The names are the platform's convention, and screen readers and guides use them. The confusion comes from
  the missing keys and description of Restore version.
- **Alternatives considered**: "Undo last change" in the menu: changes a name that tests, guides and the catalogue share.

## R3 How the version history tells them apart

- **Decision**: No change: undo stores a version with the reason "undo", restore one with "restore <version id>".
- **Rationale**: src/workspace/document_bridge.cpp and src/workspace/revision_restore.cpp already do this; the test checks it.
