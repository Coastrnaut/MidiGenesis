# Contract: words

New words. Nothing here is in the program or in a guide yet.

| Where | Text |
|---|---|
| Review window, above the notes, after a crash or the end of the session | "This recording is from an earlier session of %1. It was neither kept nor discarded." (%1: date and time) |
| Keep, when the track is there but changed | "The track "%1" isn't as it was when you played this. Arm the track you want and press Use the armed track." |
| Question at closing and at opening another song, when the recording is stored | "%n recorded note(s) for the track %1 aren't in the song yet. Keep them, discard them, or go back." |
| The same, when it could not be stored | today's words (MG-4461, MG-4499) |
| Review window, when it could not be stored | "This recording is only in this window: it could not be stored on this computer (%1)." |
| Status bar in a window that asks no questions | "A recording of an earlier session waits for your decision." |
| Notice at the start, for a song that was never saved | "A recording of a song that was never saved waits: %1 note(s), %2." with the button "Show" |
| After a decision, when the copy can't be deleted | "The stored copy of the recording could not be deleted now; the studio tries again when it starts." |
| A copy that can't be read | "A stored recording can't be read and was left as it is: %1" |
| List, a recording of a running window | "open in another window" |
| List, a copy that can't be read | its file name and "can't be read" |
| Menu and title of the list (D2) | "Recordings that wait..." / "Recordings that wait" |
| Question in the list | "Delete this recording? It can't be brought back." with Delete and Cancel; Cancel is the default |

## For the privacy guide: waits for the owner's yes

Row for the table "Where copies are kept" (both tables of `docs/guides/privacy-security.md`), with the proposed answers of D1 and D2:

> | The folder `waiting-recordings` in your local application data folder | A MIDI recording that you haven't decided about yet: its notes, the names of its track and song, where the song is, and the time. It is not encrypted and not in the song. It stays until you discard the recording, or keep it and the song is saved, also when you delete the song | You: **Keep**, **Discard**, or **Recordings that wait...** |

## For the owner, together with the row above (the reader's text)

> If your PC or the studio crashes before you press Keep, a finished recording is lost today. May the studio put it into a plain file in its own data folder on your PC, until you discard it, or keep it and save the song? It then comes back when you open that song, and a list lets you see and delete every stored recording. A recording that is still running is not covered yet.
>
> Recommended: yes. Drawback: anyone who can use your Windows account can read the notes in that file.

## For professional.md and troubleshooting.md

> While you are still recording, nothing is stored yet. If the studio or the computer stops then, that recording is lost. In a long session, stop and keep now and then.
