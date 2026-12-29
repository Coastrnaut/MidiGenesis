# Contract: words

The question of MG-4461 (`recordedTakeDropBox`: title, buttons, Go back as the default) with this text when a song is opened:

> "%1 recorded notes for the track %2 are only in this window. If you open another song now without keeping them, they are lost."
>
> "1 recorded note for the track %1 is only in this window. If you open another song now without keeping it, it is lost."

Two forms, one note and several, since decision 476; the text for closing has them, too.

| Where | Text |
|---|---|
| Status bar after Go back | "Nothing was opened: a recording waits for your decision." (`doc.open.cancelled`) |
| Status bar after a refused Keep | "Nothing was opened: the recording was not kept: %1" (`doc.open.cancelled`) |
| Status bar when the arm ends, after the way's own words | "Record arm ended: another song is shown. Arm a track of this song to record." |
| The same, when a recording stopped | "Recording stopped: another song is shown. %1 notes wait for the song %2." or "... 1 note waits for the song %1." |
| Keep in another song, or without its track | the words of MG-5279 |
| Reason at the composed song's notice | "the song was not put in place: a recording waits for your decision." or "... a recording is running." |
| Where the composed song is | "The composed song is stored in the song folder, on the branch %1. The song shown did not change." |
| The same, only in the window | "The composed song is only in this window, until you compose again or close the studio."; when storing failed, before it: "The composed song could not be stored in the song folder: %1." |
| Compose is refused | "Not composed: a composed song waits already, and %1. Keep or discard the recording first." or "Not composed: another song is being composed, and %1. ..."; while the recording runs, the end is "Stop the recording first, then keep or discard it." |
| The simple Compose page then | the same sentence, and "Then press Create again." |
| Keep, then Cancel at the question about the unsaved song or at the import | "Nothing was opened." (a part of present texts; "the song is unchanged" would be untrue) |
