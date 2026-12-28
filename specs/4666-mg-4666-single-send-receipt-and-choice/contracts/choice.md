# Contract: the list, the questions and the refusals

Texts are defaults for the owner to confirm. `{time}` is UTC to the minute, as in the notice; `{amount}` is USD with 4 decimals.

## Notice at opening (MG-4716)

Its text stays. Buttons: "Decide…" and "OK". Enter and Esc: "OK". With no request that can be decided there is only "OK".

## List

- Title: "Requests with no known outcome"
- Above the table: "The studio sent these Claude API requests, or may have sent them, and doesn't know how they ended. They may have been charged. Nothing is sent again unless you ask for it."
- Columns: Time, Model, Key, Amount held, State. A stand-in: "test request, never charged".
- A request that this window is still sending isn't in the list.
- States: "no closing line", "ended without an answer", "booked", "no charge", "not in the spending record", "its entry can't be read", "the spending record can't be read".
- Buttons: "Ask again…", "Close this record…", "Leave as it is" (Enter and Esc)
- The newest entry is chosen when the list opens.
- Empty: "No requests with no known outcome."

## Question before asking again

"Ask the Claude API again? The request of {time} may have been received and charged. A new request costs extra, and the {amount} of the earlier one stay counted against your cost limit. If the request is
still running in another window, wait for it first. The studio doesn't keep the words of a request: write it again in the AI panel. Nothing is sent before you press Send there."

Buttons "Ask again" and "Leave as it is" (Enter and Esc).

## Question before closing

"Close the record of the request of {time}? It is then no longer listed or named when the song opens. Nothing is sent. Its {amount} stay counted against your cost limit, and the number in the status
bar stays. If the request is still running in another window, wait for it first."

Buttons "Close the record" and "Leave as it is" (Enter and Esc).

For a stand-in both questions leave out the sentences about charge and amount. When the amount isn't known: "its highest possible cost isn't known".

## AI panel

- Pending: "Your next request asks again for the one of {time}." with the button "Don't ask again"
- After no known outcome: "It may have been charged." with the link "Decide…"
- Another provider is chosen, or none: "Choose the Claude API in the AI settings first; that request went there."

## Reasons why "Ask again…" isn't available

"This request is from an older version; write a new one instead." | "It was already asked for again." | "Its outcome is known." | "The spending record can't be read, so nothing can be sent." |
"It was sent for a new song that wasn't stored." | "This song is open read-only."

## Codes

| Code | When | Sent |
|---|---|---|
| `route.api.decision_not_open` (new) | closing a request that was answered, decided or asked again meanwhile, or that isn't there | nothing |
| `route.api.record_unwritable` | the line of the closing can't be written | nothing |
| `route.api.resend_*`, `journal.over_pot`, consent and privacy codes | asking again, as today | nothing |

## What never happens

A decision settles nothing, frees nothing and books nothing. A press on Enter or Esc decides nothing. Opening the list writes nothing.
