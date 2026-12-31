# Research: Restore works for every rejection

## Where rejections are stored today

| Place | Record | Names |
|---|---|---|
| Candidate decisions | `candidate.rejected` on the version | the version |
| Command line (MG-4888) | `studio.proposal.rejected` and `candidate.rejected` on the version | the version |
| Command line, older | `studio.proposal.rejected` alone | the version |
| Approval inbox | `mode.decision` on the session, choice `reject` | the candidate record's hash; the record names the version |
| Composer session | status `rejected` in the saved session state of the branch | the version |

## Decision: read the older forms and write the shared record

- **Decision**: One reader knows all five forms; the inbox and the composer session also write `candidate.rejected`.
- **Rationale**: Older songs must work (AC-1), and a shared record has a place in the order of the events, which the composer session's state doesn't have.
- **Alternatives considered**: Only new records: older rejections stay without Restore. Converting older songs on open: writes into a song that the person only looked at.

## Decision: the order of the events decides

- **Decision**: The events are read in storage order. The composer session's saved state counts as before every event, so it only counts when no event names the version.
- **Rationale**: Once a rejection or a restoration is stored as an event, it is newer than any state that an older program saved.

## Decision: a damaged record

- **Decision**: A damaged rejection counts, a damaged restoration doesn't. An inbox decision that can't be read, or whose candidate record is missing, names no version and can't count.
- **Rationale**: The safe side is "rejected": the person can press Restore again and lose nothing. It ends the difference found in MG-4888, where the promotion check accepted a damaged restoration by its kind.

## Decision: the composer session stores the record before its state

- **Decision**: First the shared record, then the session state. A record that can't be stored stays in a list, and each later save tries it again before the state.
- **Rationale**: A stop between the two leaves the version rejected everywhere it can be promoted. The other order can leave a row that says "rejected" for a version that another place offers. Refusing the rejection instead would break MG-1590, whose sentences tell the person that a later save keeps the decision.
- **Alternatives considered**: One transaction for both: MG-2901 brings that for approvals; the session state is saved through another path today.

## Decision: one read for a refresh

- **Decision**: Candidate decisions asks for all rejected versions once and looks each row up.
- **Rationale**: The reader walks all events; one walk for each row would grow with the square of the song's history.
