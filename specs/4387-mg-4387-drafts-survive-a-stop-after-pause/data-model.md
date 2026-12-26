# Data model

No new field and no new kind of content.

| Record written by | Reason | Typed text before | Typed text now |
|---|---|---|---|
| Pause, at once or later | `stage` | none | that of the newest record of the branch, or none when there is none |
| "Save and close" (Run controls) | `stage` | that of the newest record of the same version | as above |
| a stored result of an autonomous session | `stage` | none | as above |
| the window (timer, stage, close) | as today | the window's texts | the same |
| a command from outside | as asked | as asked | the same |

"Newest" is judged inside the transaction that writes the record. An emptied text is a text: it is carried as empty, and an older one doesn't come back.
