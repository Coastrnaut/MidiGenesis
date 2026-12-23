# Data model

No stored format changes. State in the window:

| Item | Meaning | Cancel / failed Save | Save | Discard |
|---|---|---|---|---|
| Song shown, Undo and Redo steps | `StudioDocument` | same | other song | other song |
| Unsaved mark (star) | `dirty()` | same | cleared by the save | gone with the song |
| File path | `path()` | same | the saved file, then the other song's | the other song's |
| Recovery journal of this window | `recovery.mgj` | same bytes | cleared by the save | cleared after the other song is shown; kept when Undo keeps the song |

`StoredSong` (result of storing a new AI song): `folder` (always complete), `notOpened` (empty when the window shows it, else the
sentence that says why not).
