# Contract: opening a song in the studio (MG-4049)

| Song file | Open | Status bar | Notice | Edit |
|---|---|---|---|---|
| intact | writable, as today | "Song workspace opened; every edit is saved as a version." | none | stored as a version |
| a damaged older version | read-only, nothing stored | "Song workspace opened read-only: the song file is damaged (...)" | one damage notice | refused, ws.health.corrupt |
| a damaged newest version | read-only on the newest intact version | as above plus "showing version <id>" | one damage notice | refused, ws.health.corrupt |
| check cannot run | read-only, nothing stored | as damaged, with the check's error | one damage notice | refused, ws.health.corrupt |
| held by another instance | read-only (MG-325, unchanged) | unchanged unless damaged | damage notice only if damaged | refused as today |

Database file: byte-identical before the open and after the window closes, in every damaged row.
