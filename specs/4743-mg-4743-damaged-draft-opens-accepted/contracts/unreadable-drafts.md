# Contract: unreadable drafts

## Core

`unreadableDrafts(service, branch, restored)`: the unreadable drafts that are newer than the one offered on `branch`, each once, newest first. No read when `restored.unreadable` is empty.

`damagedDrafts(service)`: every damaged draft of every branch (archived ones too), each once per branch, newest first. Reads every different draft. `older` is set only for those newer than the draft that the branch offers.

Both read only, hold no reader, and pass on every error that is not about the content of one draft.

`unreadableDraftsText(drafts, shownBranch, sequence)`: the warning. At most `kUnreadableDraftsNamed` (3) are named.

| Part | Words |
|---|---|
| each draft | "The saved draft of branch 'NAME' of YYYY-MM-DD HH:MM:SS UTC could not be read and was not restored. It can hold the song text, the brief and the composer session. What is stored of it is kept in the song folder (RECORD)." |
| older one, branch in front | " An older saved draft of that branch, of YYYY-MM-DD HH:MM:SS UTC, is shown instead." |
| older one, other branch | " An older saved draft of that branch, of YYYY-MM-DD HH:MM:SS UTC, can be read; it is shown when you switch to that branch." |
| older one, archived branch | " An older saved draft of that branch, of YYYY-MM-DD HH:MM:SS UTC, can be read." |
| more than three | " 1 more saved draft could not be read." or " N more saved drafts could not be read." |
| end | " The song you hear is version #N of branch 'SHOWN'." |

`unreadableDraftsStatus(drafts)`: for the status line: "A saved draft of branch 'NAME' could not be read; what is stored of it is kept." or "N saved drafts could not be read; what is stored of them is kept."

## Window

| When | Warning | Status line |
|---|---|---|
| a song is opened | the damaged drafts of the whole song and the unreadable ones of the branch in front | the words for the status line, after what stands there |
| another branch is shown | only those that no warning has named since the opening | the words for the drafts of that branch |

## Damage report

In place of "no version uses it", for a part that is a draft: "a saved draft of branch 'NAME' of YYYY-MM-DD HH:MM:SS UTC (RECORD), in no version; it can hold the song text, the brief and the composer session".
