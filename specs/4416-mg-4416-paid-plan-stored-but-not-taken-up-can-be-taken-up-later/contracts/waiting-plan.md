# Contract: a waiting plan in `studio song create` and `studio song status`

IDs stand for `ID`, the draft for `DRAFT`. All refusals: exit 7, 0 calls, nothing stored.

| Call (with `--resume`) | Outcome |
|---|---|
| a readable plan waits | exit as the reached step gives; `plan.taken_up` true, `calls` 0; warning line: `the stored plan of request ID was taken up; nothing was sent` |
| the same, after a newer request | the line goes on: `; the newer request ID2 brought no plan (failed / refused / its outcome is unknown / its plan can't be read) and was not resent` |
| `--abandon-uncertain`, a readable plan waits | `studio.song.plan_stored`: `a paid plan is stored in this song (request ID) and not used yet; nothing was sent. Run the command with --resume alone to take it up free, or with --abandon-stored-plan ID to give this paid plan up and ask for another one, which costs again` |
| `--abandon-stored-plan ID` of the waiting plan | the request runs as a first one; `abandoned` lists ID, and a newer request that brought no plan, which a warning line names; its outcome may be unknown, and it is not resent |
| a readable plan waits, and `--provider` is named | taken up all the same; the provider isn't asked, so the check for notes that an AI wrote (MG-4378) refuses only when the song itself would be made |
| `--plan-prompt N`, a readable plan waits | `studio.usage.plan_prompt`, exit 2, as for a plan that was used |
| the option in the help and the command list | `--abandon-stored-plan ID: give up the paid plan ID that waits in this song and ask for a new one; the new one costs again` |
| `--abandon-stored-plan` with another ID | `studio.song.plan_stored`: `no plan with this ID waits; the one that waits is ID` or `no stored plan waits in this song`; `nothing was sent` |
| a damaged plan, no other one | `studio.song.uncertain`: `the stored plan of request ID can't be used: WHY; nothing was sent. Use a copy of the song that still holds it, or add --abandon-uncertain to ask again (a new request, booked and paid again)` |
| WHY | `its text is missing in this copy of the song or doesn't match its fingerprint`, `its parts are missing in this copy of the song or don't match their fingerprint` or `it was made for another brief` |
| before a request that passes a stored plan by (`--abandon-stored-plan ID`, or `--abandon-uncertain` with a damaged one) | one line on standard error, also with `--json`: `the stored paid plan of request ID is not used: a new request follows, which is booked and paid again. The stored plan stays in the song` |
| `--dry-run`, a readable plan waits | the warning reads `the stored plan of request ID would be taken up; nothing is sent`; the song is unchanged |
| the flow can't note that the plan is used | the store's code; the message ends `the song could not note that the stored plan of request ID is used. Nothing was sent and the plan stays in the song: give the same command with --resume again` |
| refused plan, unknown outcome | the texts of today |

**Error of a command that failed after the plan was stored**: instead of "... and is not stored in the song": `; the provider's reply is returned with this error; the plan made from it is stored in the song on DRAFT: --resume takes it up and sends nothing`.
The marker lines around the reply stay as MG-4363 has them.

**`song status`**: `waiting_plan` {`attempt`, `readable`}, present only while a plan waits or a damaged one is the last; `note` gets `A paid plan waits (request ID): song create --resume takes it up; nothing is sent.` or `The stored plan of request ID can't be read.`

**Studio, AI song flow, step Plan**: `The stored plan can't be read in this copy of the song; nothing was sent. Ask for a plan when you are ready.`
