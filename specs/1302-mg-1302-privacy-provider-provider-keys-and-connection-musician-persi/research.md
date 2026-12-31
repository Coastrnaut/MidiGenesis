# Research: MG-1302

## R1. Where to hold the key
- Decision: a `CredentialStore` implementation in memory (`SessionCredentialStore`).
- Rationale: `StudioConnectCommitPort::storeKey` already writes through a `CredentialStore` and rolls back on failure, so
  the existing commit order, consent and settings handling apply unchanged.
- Alternatives: an environment variable (visible to child processes, against "never read or log credentials"); an
  encrypted temporary file (still on disk).

## R2. Keep MG-1300 stable
- Decision: a new `keyCustodyChoices` beside `connectRecoveryOffers`.
- Rationale: MG-1300's contract says "exactly work offline and use a local model"; changing it would reopen a passed
  feature (cycle-time rule 8). The dialog uses the new function; MG-1300's test keeps its meaning.
- Alternatives: add SessionOnly to `connectRecoveryOffers` (breaks the passed contract).

## R3. No second request
- Decision: commit the failed attempt's `ValidationOutcome` with a new port.
- Rationale: `ClaudeConnector::commit` takes the outcome and does no network work; the key was already checked.
- Alternatives: run `connect` again (a second model list request the musician did not ask for).

## R4. Proving "never on disk" and "gone after restart"
- Decision: raw-byte canary search of every file in the run's settings and consent folder (MG-1300 method), a mock
  keyring that counts store calls (0 expected after the choice), and fresh objects over the same folder finding no key.
- Rationale: the same, already reviewed method; the holder has no persistent part.

## R5. What was built instead of R1 and R2 (2026-12-31)
- Decision: no second store class and no `keyCustodyChoices`. The store object of a window has a place for the session's key,
  and the one function that reads a Claude key asks it first.
- Rationale: rollback, "Remove key" and the check for an earlier key read the store itself. With a memory store in its place
  they would have treated the session's key as a stored one and could have written it to the key store.
- The library of the earlier branch (4dfbaf16cb) had no caller and is not taken over.
