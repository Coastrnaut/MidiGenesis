# Contract: window text when nothing was stored (MG-4998)

`SENT` is `1 request was sent to the AI and may be charged` or `N requests were sent to the AI and may be charged`.

| Requests sent | What happened | Window text |
|---|---|---|
| 0 | anything | `Not created: <reason>` (unchanged) |
| 1 or more | an answer waits in the window | `SENT. The AI's answer arrived but is not stored in the song: <reason>. It is only in this window. Store the answer tries again; nothing is sent again.` (MG-4448's text after `SENT.`) |
| 1 or more | no answer waits, the end can't be stored | `SENT; nothing is sent again by itself. The action's result could not be stored: <reason>` |

The model is asked exactly as before; the Create button behaves as before.
