# Contract: the answer line and the notice

## When the line is written

| What happens | Way | Not written when |
|---|---|---|
| The edit was stored as a candidate | `in_song` | storing failed; song in memory |
| Apply worked | `in_song` | song in memory: written once its folder is stored |
| The brief's song is on the draft line, or the brief is in the song's record (written before the repair question) | `in_song` | song in memory |
| "Save the answer as a file" wrote all of it | `file` | the write failed |
| "Discard the answer", "Delete the reply", or a stand-in's answer that is let go without a question | `dropped` | "Go back"; and not before the answer is really gone: a later question may keep the window open |
| The notice was closed with OK | `told` | a window that asks no questions |

The first way that applies is written; later ones add no line.

## Wording (new, for the owner)

Title when no request is listed, no amount is held for an unlisted request and the record isn't missing (else MG-4716's), also beside a damaged or newer line or an unreadable folder: `Claude API answers with no record that they were kept`

Group for the opened song:

> These requests for this song were answered, but there is no record that the answer was kept: the studio may have stopped
> before that, or the record could not be written. Look first in this song's candidates and draft lines, in a file that you
> saved, and in an AI window that is still open. If the answer is in none of them, its text is lost; an encrypted copy in the
> song's transcripts can't be shown by the studio. The studio did not send them again and will not send them again by itself. They are listed only this once.

Group for new songs, at the studio's start or in the New song with AI window: the same, but it begins

> These requests were made in the New song with AI window for a song that had no folder then. They were answered, but there is no
> record ... Look first in your recent songs, in a file that you saved, and in a New song with AI window that is still open. ...

Line: `<yyyy-MM-dd HH:mm> UTC - <model> (key <label>), cost 0.0110 USD` or `, cost unknown`; a stand-in adds `, mock, never charged`.
At most 20, then `and N more answers, named the next time`; only the listed ones are marked as told.

More than 20 open requests (MG-4716): the newest 20 are listed, and each group ends with `and N older ones`; the answers follow.

Requests of the New song with AI window without a closing line: removed by the join for gate 13. Ruling 450 names them at every
opening of any song (MG-4716's wording); the start doesn't name them again.

After the lines of the group for new songs:

> The record of these requests, without their text, is in \<folder\>. Your Claude account shows what they cost.

The last sentence is left out when every listed answer is a stand-in's.

When records of new songs can't be read in full (in the notice after that, else as a status line at each start):

> N record(s) of Claude API requests can't be read in full, so an answer for a new song that was not kept may be missing here.
> Check your Claude account.

Status line in a window that asks no questions: `%1 answer(s) of the Claude API for this song have no record that they were kept.`; for the New song
window `%1 answer(s) of the Claude API for a new song have no record that they were kept.`

Status line for those without a closing line: removed by the join for gate 13 (see above).

Only answers whose text MG-5231 could not store are named (FR-015).

MG-5277 (FR-016), for the owner (C:/GIT/MidiGenesis-tmp/closeout/words-4803-4666-g13.md, part 6):

Title when nothing else is listed: `Claude API amounts given back`

> These requests were never sent: the studio stopped after it held an amount for them and before it recorded them. Nothing was
> charged for them, and the amount no longer counts against your cost limit.

Line: `<yyyy-MM-dd HH:mm> UTC - up to 0.0110 USD`

Status line in a window that asks no questions: `%1 amount(s) held for Claude API requests that were never sent no longer count against your cost limit.`
