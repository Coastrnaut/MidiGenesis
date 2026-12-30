# Contract: the notice before a part is made private

The first three sentences are those of MG-4303 and don't change. Then (drafts until the owner has seen them; new ones are marked):

| Case | Text |
|---|---|
| every place read whole, no send | No earlier send of this song is recorded. |
| sends, at most 5, the newest first | Sent earlier: TIME to AI; TIME to AI; and N more. |
| **new**: a send without a recorded end | TIME to AI (cut off, may have been sent) |
| damaged lines | 1 line of the record of earlier sends can't be read, so sends may be missing here. / N lines ... |
| **new**: places that can't be read | MidiGenesis can't read PLACES, so sends may be missing here. |
| **new**: a song without a song folder | This song has no song folder, so sends of it aren't recorded under its name. |
| **new**: `studio private add`, always, last | The records of a studio that was started with --profile aren't read here, so sends may be missing here. |

PLACES are joined with "and", in this order: "this song's own record", "the record of Claude Code calls", "the record of Claude API calls". The cases can follow each other; the first one stands alone.
The sentence "The record of earlier sends can't be read." is no longer used.

In the New song window, when the link can't be written: "The song is stored in FOLDER. MidiGenesis couldn't note which AI requests this song came from. The list of earlier sends under Edit > Private parts may leave them out."

`studio private add` gives the same text in `notice`. It reads the usual data folder of the studio, or that of the settings file named by MIDIGENESIS_STUDIO_SETTINGS.
