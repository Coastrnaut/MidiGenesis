# Contract: the answer line and the notice

## When the line is written

| What happens | Way | Not written when |
|---|---|---|
| The edit was stored as a candidate | `in_song` | storing failed; song in memory |
| Apply worked | `in_song` | song in memory: written once its folder is stored |
| The brief's song is on the draft line, or the brief is in the song's record | `in_song` | song in memory |
| "Save the answer as a file" wrote all of it | `file` | the write failed |
| The encrypted copy is in the transcripts | `transcript` | none was stored |
| "Discard the answer", "Delete the reply", or a stand-in's answer that is let go without a question | `dropped` | "Go back" |
| The notice was closed with OK | `told` | a window that asks no questions |

The first way that applies is written; later ones need no line.

## Wording (new, for the owner)

Title when only these calls are listed: `Claude API answers that were not kept`

Group for the opened song:

> These requests for this song were answered, but there is no record that the answer was kept: the studio may have stopped
> before that. If an AI window still shows the answer, save it there. Otherwise its text is lost, unless the song's transcripts
> hold it. The studio did not send them again and will not send them again by itself. They are listed only this once.

Group in the New song with AI window: the same, but it begins

> These requests were made in the New song with AI window for a song that was not saved. They were answered, but there is no
> record ...

Line: `<yyyy-MM-dd HH:mm> UTC - <model> (key <label>), cost $0.0110` or `, cost unknown`; a stand-in adds `, mock, never charged`.
At most 20, then `and N more answers`.

Status line in a window that asks no questions: `%1 answer(s) of the Claude API for this song were not kept.`; for the New song
window `%1 answer(s) of the Claude API for a new song were not kept.`
