# Contract: words

The question of MG-4461 (`recordedTakeDropBox`: title, buttons, Go back as the default) with this text when a song is opened:

> "%n recorded note(s) for the track %1 belong to the song in the window. If you open another song now without keeping them, they are lost."

| Where | Text |
|---|---|
| Status bar after Go back | "Nothing was opened: a recording waits for your decision." (`doc.open.cancelled`) |
| Status bar after a refused Keep | "Nothing was opened: the recording was not kept: %1" (`doc.open.cancelled`) |
| Status bar when the arm ends | "Record arm ended: another song is shown. Arm a track of this song to record." |
| The same, when a recording stopped | "Recording stopped: another song is shown. %n note(s) wait for the song %1." |
| Keep in another song | "This recording belongs to the song %1. Go back to it (Undo), then keep it. Nothing was written." (`record.other_song`) |
| Reason at the composed song's notice | "a recording waits for your decision" or "a recording is running" |
| Review window, first line | today's text, then "For the track %1." or "For the track %1 of the song %2, which isn't shown now." |
