# Contract: opening a song in the studio (MG-4049)

| Song file | Open | Status bar | Notice | Edit |
|---|---|---|---|---|
| intact | writable, as today | "Song workspace opened; every edit is saved as a version." | none | stored as a version |
| a damaged older version | read-only, nothing stored | "Song workspace opened read-only: the song file is damaged (...)" | one damage notice | refused, ws.health.corrupt |
| a damaged newest version | read-only on the newest intact version | as above | one damage notice, which also says "The newest version is damaged; showing version <id>" | refused, ws.health.corrupt |
| check cannot run | read-only, nothing stored | as damaged, with the check's error | one damage notice | refused, ws.health.corrupt |
| held by another instance | read-only (MG-325, unchanged) | unchanged unless damaged | damage notice only if damaged | refused as today |
| an older schema, intact (amendment 001) | writable, upgraded after its safety copy and checked again | as intact | none | stored as a version |
| empty (amendment 001) | writable, as a new song | as intact | none | stored as a version |
| an older schema and damaged (amendment 001; exception to FR-002) | refused: neither upgraded nor changed, no song attached | the refusal | one refusal notice | none (nothing is open) |
| cancelled during the check, before any upgrade | not opened (`doc.open.cancelled`): nothing stored, no safety copy, lock released | "...cancelled; nothing was changed" | none | none |
| after an upgrade began | no Cancel shown or honoured; the open ends upgraded | as intact (never "cancelled") | none | stored as a version |
| a second open while one runs (any way: window, recent song, New Song) | refused (`doc.open.busy`), nothing created | "A song is being opened; wait until it is open." | none | none |

Database file: byte-identical before the open and after the window closes, in every damaged row.
The status bar names the damage; the notice names it too and, for a damaged newest version, the version shown.
