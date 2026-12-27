# Research: A paid answer of another model is kept

## Where the answer is lost

- **Decision**: change the one place that compares the answering model with the pinned one (`RecordingProvider::send`); the text moves to `refusedText`.
- **Rationale**: every paid Claude request of the studio passes it, and `refusedText` already means "arrived, not used". The answer box, the encrypted copy and the command line read it already.
- **Alternatives considered**: a new field (every reader would have to learn it); a store inside that layer (it knows neither the song nor the kind of answer).

## How an answer is told from the later stop

- **Decision**: the refusal of a received answer carries the status 200 of the answer; the later refusal carries none. One function, `answeredByOtherModel`, reads both.
- **Rationale**: both have the same code. The existing question "did this leave the computer?" also uses the status, so the number of requests, the booking and the session journal become right without a change of their own. Before, a paid answer without reported usage counted as never sent.
- **Alternatives considered**: a new code for one of them (the codes are documented and tested); a check of the message text.

## Safety checks

- **Decision**: none is added. The checks for size, hidden characters and injected instructions run in a layer below the model comparison, so an answer that reaches it has passed them; an answer they deny never gets there as a good one.
- **Alternatives considered**: running them again on the refused text (the same result twice).

## Where each answer is kept

- **Decision**: contextual actions and sessions: "Refused AI answers". Plans: the refused plan of the song, or "Kept AI plans" for Compose. Verb panel and brief editor: their answer box.
- **Rationale**: these places exist and the person knows them. A plan has no notes, so a record of notes couldn't hold it.
- **Alternatives considered**: everything as one list in AI activity (needs a new kind of record with the words of the answer, which MG-4131 excludes).

## Revision requests

- `RevisionRequestPanel::setSender` has no caller in the product, so no paid answer can arrive there.
