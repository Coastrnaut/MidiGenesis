# Contract: the answer line and the notice

## When the line is written

| What happens | Way | Not written when |
|---|---|---|
| The edit was stored as a candidate | `in_song` | storing failed; song in memory |
| Apply worked | `in_song` | song in memory: written once its folder is stored |
| The brief's song is on the draft line, or the brief is in the song's record | `in_song` | song in memory |
| "Save the answer as a file" wrote all of it | `file` | the write failed |
| "Discard the answer", "Delete the reply", or a stand-in's answer that is let go without a question | `dropped` | "Go back" |
| The notice was closed with OK | `told` | a window that asks no questions |

The first way that applies is written; later ones need no line.

## Wording (new, for the owner)

Title when only these calls are listed: `Claude API answers that were not kept`

Group for the opened song:

> These requests for this song were answered, but there is no record that the answer was kept: the studio may have stopped
> before that. If an AI window still shows the answer, save it there. Otherwise its text is lost; an encrypted copy in the
> song's transcripts can't be shown by the studio. The studio did not send them again and will not send them again by itself. They are listed only this once.

Group for new songs, at the studio's start or in the New song with AI window: the same, but it begins

> These requests were made in the New song with AI window for a song that had no folder then. They were answered, but there is no
> record ...

Line: `<yyyy-MM-dd HH:mm> UTC - <model> (key <label>), cost 0.0110 USD` or `, cost unknown`; a stand-in adds `, mock, never charged`.
At most 20, then `and N more answers`.

After the lines of the group for new songs:

> Where to look: a New song with AI window that is still open; the record of these requests, without their text, in \<folder\>;
> and your Claude account for what they cost.

When records of new songs can't be read in full (in the notice after that, else as a status line at each start):

> N record(s) of Claude API requests can't be read in full, so an answer for a new song that was not kept may be missing here.
> Check your Claude account.

Status line in a window that asks no questions: `%1 answer(s) of the Claude API for this song were not kept.`; for the New song
window `%1 answer(s) of the Claude API for a new song were not kept.`
