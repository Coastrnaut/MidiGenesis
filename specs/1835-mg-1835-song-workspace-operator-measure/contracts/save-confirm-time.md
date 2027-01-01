# Contract: confirmed save time

| Event | confirmedAtMs / confirmDelayMs |
|-------|--------------------------------|
| autosave confirms a store (sync or writer thread), clock set | clock(), clock() - oldest edit of the batch |
| clock not set | unchanged (empty) |
| store fails / refused / in flight | unchanged |
| new edit pending after a confirmed save | unchanged |
| read-back confirms a lost save, nowMs given | nowMs, 0 (confirmedByReadBack true) |

## In the window (the save label at the bottom)

| Case | Tooltip and screen-reader description |
|------|----------------------------------------|
| nothing stored since the song was opened | {status}. Nothing has been saved since this song was opened. |
| a version was stored | {status}. Last saved at {date and time}. |
| the last save failed | {status}. {reason} Choose Edit > Retry save, ... Last saved at {the earlier time}. |
| classic song (no song folder) | {status}, as before |

The label's text and its accessible name stay as they are.
