# Quickstart: MG-4049

Build mg_studio_tests; run `ctest --preset agent-ninja-release -R "^backlog\.mg4049\."`:
- `backlog.mg4049.ac01_damaged_older_version` - notice and status name the damage and the ways on; an edit is refused with
  ws.health.corrupt; database bytes equal before and after.
- `backlog.mg4049.ac02_damaged_newest_read_only` - the newest version damaged: opened read-only on the earlier version, named.
- `backlog.mg4049.ac03_intact_song_saves` - an intact song opens writable, an edit is stored as one version; a timer on the window
  check is recorded as run on a thread other than the window's (`songDamage().checkedOffWindowThread`).
- ac04-ac08 (amendment 001): an older song upgraded, an empty file, an old damaged song refused, a recent song, the progress
  and Cancel during the check; ac09: a New Song attach during an open's check is refused `doc.open.busy`; ac10: after an
  upgrade no Cancel is shown or honoured and the open is never reported cancelled.
Planted fault: `checkSongFile` returns "clean" without checking: ac01 fails (an edit is stored, the bytes change).
