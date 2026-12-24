# Contract: the action window while a model is asked

| Part | Object name | Words |
|---|---|---|
| Status before the first request | `contextActionStatus` | Checking the connection. Nothing has been sent yet. |
| Status | `contextActionStatus` | Asking the model for alternative 2 of 3. Each answer is stored as soon as it arrives. |
| Status with one alternative | `contextActionStatus` | Asking the model. The answer is stored as soon as it arrives. |
| Progress | `contextActionProgress` | how many of the alternatives have ended, "1 of 3"; accessible name "Alternatives that have ended". No moving bar, so nothing moves with reduced motion |
| Time | `contextActionElapsed` | 1:05 |
| Button | `contextActionCancel` | Cancel request |
| Status after Cancel | `contextActionStatus` | Cancelling. An answer that still arrives is stored; nothing more is sent. |

After Cancel, when the action has ended:

- some stored: "1 of 3 alternatives stored; they wait in Approvals. You cancelled the rest after 2 request(s); nothing was sent again. The song has not changed."
- nothing sent yet: "Cancelled: nothing was sent, and no candidate was stored."
- none stored: "Cancelled after 1 request(s): no candidate was stored. The request may be charged all the same. Nothing was sent again."

Another action asks already: "Not created: another AI action is asking the model. Wait until it has ended, or cancel it there. Nothing was sent."

**Closing** while a paid request runs, the action window and the studio alike (box `sessionRequestRunsBox`, words of MG-4399):

| Part | Words |
|---|---|
| Title | The AI is still working |
| Text | A paid request to the AI is still running. If you stop it, it may be charged all the same, and its answer may not arrive. You will be asked about every answer that has arrived. |
| Buttons | Stop the request and close; Keep the window open (default, Escape) |

For an action every answer that arrives is stored, so nothing is left to ask about. When one can't be stored, the window stays open and says so with the words of MG-4400; the studio's
status bar says "Not closed: an AI answer isn't saved in the song."
