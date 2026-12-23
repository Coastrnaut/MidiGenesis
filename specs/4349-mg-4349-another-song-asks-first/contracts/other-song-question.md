# Contract: the question before another song

**Shown** when the song is unsaved and not in a song folder, on every way of FR-001.

- Text: `The song has unsaved changes.`
- With Undo: `Save them first, or discard them (Undo still brings the current song back).`
- Without Undo: `Save them first, or discard them. Discarded changes are gone: Undo cannot bring them back.`
- Buttons: Save (default), Discard, Cancel (also Escape and the close button).

**Codes** (the message is a whole sentence for the person):

| Code | When | The song in the window |
|---|---|---|
| `doc.open.cancelled` | Cancel: `Nothing was opened; the song in the window is as it was.` | unchanged |
| `doc.open.not_saved` | Save failed, no file chosen, or the song changed while the file was chosen: `Not saved: <reason>. Nothing was opened.` | unchanged by the way, still unsaved; no file is written |
| `import.cancelled` | both, for Import MIDI and song texts, as before | unchanged |

**A new AI song that was stored but not opened**: `The new song is saved in <folder>, but not opened. <reason> You find it in the recent
songs (File > Start screen...).` on the status bar and as a notice; the folder is first in the recent songs.
