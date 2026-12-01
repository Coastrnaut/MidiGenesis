# Contract: fault_edit_child

`fault_edit_child <song-folder> drag | debounce | debounce-elapsed | acked | count | commit <statement> <before|after>`

- QApplication on the inherited offscreen platform; StudioDocument attached to the folder; autosave 500 ms / 2000 ms; seed
  and edit A stored with flushAutosave; prints `ACK <json>` (A acknowledged).
- `drag`: beginPreview(B) -> READY. `debounce`: setComposition(C) -> READY. `debounce-elapsed`: setComposition(C), event
  loop 2600 ms -> READY (with the fingerprint after). `acked`: setComposition(C), flushAutosave -> READY.
- `count`: `STMT <n> <verb>` for each statement of C's write transaction, then `DONE`; exit 0.
- `commit`: blocks in the statement hook at that statement and phase -> READY.
- Exit codes: 2 usage, 1 error, 3 point not reached.
