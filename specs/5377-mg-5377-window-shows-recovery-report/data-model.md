# Data Model: MG-5377

Nothing new is stored; the report is that of MG-3054 (`SongRecoveryReport`).

| Kept by the document while a song is open | Rule |
|---|---|
| report or its error code | made once at attaching; dropped when the song is closed |
| recovered | true only when the person chose Recover |

Shown first word: Recovered when `recovered`, else Opened. Equal to the last saved version is said only when no check failed.
