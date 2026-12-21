# Research: Resume a submitted batch after a restart

## R1 Where records are kept

- **Decision**: one file per record in `<song folder>/batches/`.
- **Rationale**: archives and backup copies hold the song database only, so FR-011 holds without a new exclusion rule.
  Restoring an older copy of the database cannot forget a paid batch. No migration is needed. The analysis shelf (MG-1484)
  keeps files beside the song in the same way.
- **Alternatives**: a table in the song database (a migration, archive scrubbing, and a restore would lose or repeat a
  record); one file for all records (each change would rewrite the record of every open batch).

## R2 How a file is written

- **Decision**: a new record is refused when its file exists; an update replaces the file through the durable writer
  (temporary file, flush, replace).
- **Rationale**: a crash leaves the old or the new record (FR-009). MG-1025 tests that writer with failures and kills.
- **Alternatives**: plain writes (a crash can leave half a record).

## R3 What the record needs

- **Decision**: per request the highest amounts at the time of sending, both the counted cost and the uncached equivalent,
  and whether a structured answer was asked for. The sender uses these stored amounts also before a restart.
- **Rationale**: the amounts are then the same before and after by construction (SC-003), also when prices change.
- **Alternatives**: keep the request text (private content on disk, against MG-1330 FR); compute amounts again (not possible
  without the text).

## R4 Checking an answer without the request

- **Decision**: check against an empty request with the same model and, where recorded, a structured answer. That refuses
  every tool call, because no tool was offered by an empty request.
- **Rationale**: it reuses the one check every answer goes through. Track names withheld by the privacy filter stay withheld.
- **Alternatives**: skip the check (an unchecked answer would reach the window).

## R5 When the window reads records

- **Decision**: when the document reports a change and its song folder or read-only state differs from the last one. While a
  batch request runs, the change waits until it ended.
- **Rationale**: songs are opened from several places; the document is the one place all of them pass. The sender is used by
  one thread at a time.
- **Alternatives**: a call at every place that opens a song (a new place would be forgotten).

## R6 Uncertain amounts

- **Decision**: a "saved" record is booked once at its highest amounts and then marked "uncertain". An "uncertain" record is
  shown and not booked.
- **Rationale**: it was booked by the session that marked it, and session totals start at zero after every restart.
