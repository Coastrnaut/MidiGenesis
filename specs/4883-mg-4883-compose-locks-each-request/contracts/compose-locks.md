# Contract: Compose with an AI and locks (MG-4883)

## Order of the questions

| When | Questions, in this order |
|---|---|
| Press OK | AI allowed, private mark, **lock**, a place for the paid answer (Claude), recipient |
| Before each request, in the job | the layers' own questions; **lock** before money is reserved and again right before the connection |

The rule is `ws::lockInTheWayOfSend` with `wholeSong` (MG-4740). The second question is answered with "go" when another song, folder or branch is open than at the press (MG-4843's `composePlace()`); a changed version is still the same song.
It may be asked several times for one request, changes nothing and sends nothing.

## Ways covered

| Way | Planner | First request | Second request |
|---|---|---|---|
| Claude | `planWithStructuredFallback` | yes | the repair: yes |
| local or compatible model | `planWithFallback` | yes | the second try: yes |
| offline | none | sends nothing; unchanged | |

## Code

`compose.locked`: the job ends as failed, no song is made offline, and nothing of the open song changes. Paid answers stay kept (MG-4802).

`private.*` (MG-4338) ends the job in the same way, for both ways of Compose.

## Wording (new; for the owner)

`{locks}` is wording 1 of MG-4740: "a new song cannot take the place of this one, because this song holds locked music: ... Unlock it and ask again, or make the new song in
a song folder of its own".

1. At the press: "Not sent: {locks}."
2. Before the first request: "Compose: nothing was sent: {locks}."
3. Before the second request: "Compose: the AI's answer could not be used, and it was not asked again: {locks}."
4. A private mark set after the press: 2 and 3 with the reason of the private mark (MG-4338) in place of {locks}, without its "Not sent: ", for example
   "Compose: nothing was sent: this song is private as a whole. Remove the mark in "Private parts" if an AI may see it."

If the window is closed first, the job's text is "nothing was sent: the window was closed."; nobody sees it.
