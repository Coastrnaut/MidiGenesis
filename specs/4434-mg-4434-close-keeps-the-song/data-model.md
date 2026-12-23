# Data model

No stored format changes. State in the window when an unsaved song is saved outside a song folder:

| Item | Saved | Song changed meanwhile | No file, or the file cannot be written |
|---|---|---|---|
| Chosen file | holds the song asked about | not touched | not touched |
| Song shown | the same | the one that came meanwhile | the same |
| Star (`dirty()`) | gone | stays | stays |
| Undo steps | the same | the first song is one step back | the same |
| File path | the chosen file | as before | as before |
| Recovery journal of this window | deleted | stays | stays |

`asked`: the `revisionToken()` of the song that the question or the file window was about. It lives only during the question.
