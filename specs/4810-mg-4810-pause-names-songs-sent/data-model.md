# Data Model: A factory pause names the songs already sent

Nothing new is stored. Two numbers exist while a start runs:

| Name | Meaning | Rule |
|---|---|---|
| songs sent before | sent by the calling command since its start, before this batch's turn | 0 or more; 0 outside the command for several batches |
| songs sent | sent by this batch in this start | 0 or more; a song whose request did not leave is taken back |

The number in a message is the sum of both. `status.json` keeps its format; only the text of `message` changes.
