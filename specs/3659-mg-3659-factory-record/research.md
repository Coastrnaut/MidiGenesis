# Research: MG-3659

## R1 Event log form
- **Decision**: JSON Lines. Each line is the canonical JSON of the event, holding its own sha256, which is computed over the event without that field. `prev` chains each event to the one before it, so a deleted, reordered or edited line breaks the chain.
- **Alternatives**:
  - One JSON file rewritten on each append. Rejected: it is not append-only, and a crash mid-write loses everything.
  - A separate .sha file per event. Rejected: too many files.

## R2 Flush
- **Decision**: Open the log in binary append mode, write one line, flush, then close. A torn last line is detected by the checker, never repaired.

## R3 Header
- **Decision**: The header is written with `midi::writeFileAtomic`, after an existence check. Its own sha256 is computed without the field. Event 1 points to it in `prev`.

## R4 Secrets
- **Decision**: A deterministic scan of every string value, at write and at check, with the clarified rule. The scan skips values under sha256 keys.

## R5 State
- **Decision**: State is derived only from the event log (FR-006), never stored separately, so it cannot drift.
