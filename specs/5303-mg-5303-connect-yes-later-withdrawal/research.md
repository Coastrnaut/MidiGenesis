# Research: A withdrawal after the yes to connect wins

Read at 3ecb35dab8. No outside source was needed: rule and words are the project's own.

## R1. Where the time passes

`ConnectClaudeDialog::startConnect` starts `validate` on a worker thread. `onChecked` calls `commit` when the list is there: `keepModelList`, `storeKey`, `recordConsent`, `applyProfile`. `recordConsent` calls `ConsentStore::grant`, and `ConsentStoreFile::rewrite` reads the withdrawals at its start as "the person's yes". That is right for a press that stores at once, and wrong here.

- **Decision**: the moment is noted at the press and handed down.
- **Rationale**: it is MG-4365 FR-003 word for word. The stored number then decides also for a withdrawal in the very last moment, with no further check.
- **Alternatives considered**: (a) store the permission at the press and take it back on failure: a permission would count while the key isn't checked, and the model isn't known yet. (b) Only compare before and after, and store with today's number: a gap stays between the comparison and the storing. (c) Compare clock times: MG-4365 forbids it.

## R2. Withdrawals that couldn't be stored

They live in the program's memory with an order number; a yes for the same way that comes later ends them (`rememberYes`). Today `rewrite` calls it after the file is written, with "now". A withdrawal between the yes and that call would be ended by an older yes.

- **Decision**: the yes carries its order number.
- **Rationale**: the same rule for stored and unstored ones. The change also closes the small gap that `rewrite` has while it waits for its lock.

## R3. Doubt

- **Decision**: the record can't be read at the yes: the connection isn't saved, also when the record can be read again later. Entries that are damaged or missing after the noted number: the same. A press at which the record couldn't be read never stores a new permission, also when a saved one counted at the look before the key and was withdrawn since (F1 of the outside reading). Text: today's "saving the permission to contact Claude failed; try to connect again" inside "The connection could not be saved securely (…). Nothing was changed."
- **Rationale**: a later withdrawal can't be told from an earlier one without the noted number.
- **Alternatives considered**: refuse before the list is fetched. It would save one request, but the same press works today when the person has a permission that counts; the later look keeps that.

## R4. The sentence

Every sentence about a withdrawal in the program, and why it does or doesn't fit:

| Where | Words | Fits |
|---|---|---|
| online_offer.cpp | "Consent for the AI provider was withdrawn, so the studio continues offline and sends nothing more." | no: the studio may be connected with another key or model |
| provider_studio.cpp | "All consents were taken back: AI providers, AI verbs, …" | no: an answer to the button |
| consent.cpp | "consent was revoked; nothing was sent" | no: the key was sent |
| cli_studio_route.cpp | "the consent was withdrawn before Claude Code started; nothing was sent" | no: another program |
| ai_connection.cpp | "the consent was withdrawn" | yes, as the reason |
| claude_connect.cpp | "Connecting was cancelled. Nothing was stored." | yes, as the sentence |

- **Decision**: "Connecting was cancelled. Nothing was stored. (the consent was withdrawn)". The brackets are how this window already adds a reason ("(pinned: …)", "(code: message)").
- **Alternatives considered**: the sentence alone. The person wouldn't learn why, and pressed nothing that cancels.

## R5. Every place that stores a yes

| Place | Between the yes and the storing | This feature |
|---|---|---|
| Connect window, from the start screen and from the studio's connection | the model list, seconds | yes |
| Paid test client, `connect` | the model list, seconds | yes |
| Consent dialog (`confirmRecipient`) | nothing; the dialog closes and stores | as it is |
| AI verbs with the Claude API, Claude Code, song batches | nothing; noted "directly before storing" (MG-4365) | as it is |
| `studio consent record` for mock and replay | nothing; the command stores at once, and nothing is sent on these consents | as it is |
| Import of consents from old settings | no yes; counts as given before every withdrawal | as it is |

## R6. A saved permission that counted at the press

It is used and not written again (MG-4855). When it was withdrawn meanwhile it doesn't count any more, so the look before the key finds the withdrawal, and nothing is stored in its place.
