# Data model: The Brief panel follows the branch and the song in front

No stored format changes.

| Thing | Where | Rule |
|---|---|---|
| Brief of a branch | the branch's saved drafts, `composer.brief` | shown when the branch comes to the front; replaced only by typing |
| Plan text of a branch | the branch's saved drafts, `mgl.source` | as before |
| Text as loaded | in the panel, in memory | set at each load; differs from the fields only after typing or a template |
| Brief as loaded | in the panel, in memory | gives the value of every field that the person has not changed since the load |
| Unreadable brief | in the panel, in memory, until it is copied into a file | set at a load that fails; cleared by the first edit or the next load |
| Kept text file | the song folder | new name each time; never replaces a file |

## What happens to a text T that was typed, and the song's text S

| When | S | T | Result |
|---|---|---|---|
| Switch, T stored or storable | any | on the old branch | T is stored there; the new branch's text is shown |
| Switch, T not storable | any | only in the window | file for T, then the switch; no file possible: no switch |
| Opening | none | typed before | T stays and becomes the song's |
| Opening, T not storable | none | typed before | T stays in the panel, file for T; no file possible: the window says that T is only there |
| Close, T not storable, or typed in a read-only song | any | only in the window | file for T and a message; no file possible: the person decides |
| Opening | S = T | typed before | nothing to do |
| Opening | S differs | typed before | S is shown, file for T |
