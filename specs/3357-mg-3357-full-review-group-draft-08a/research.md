# Research: limit stop record (MG-3357)

## R1 Where the stop is known
- Decision: from each window's last attempt (WindowAttempt: `stoppedAtToolLimit`, `failureCode`).
- Rationale: MG-3518 already flags the tool-step limit; the output limit has its own failure codes (`provider.max_tokens`
  for plain replies, `tool.arguments_truncated` for tool calls cut at the limit, MG-1954).

## R2 Durable store
- Decision: a workspace event (`compose.limit_stop`, subject the final revision), written through the service like the
  MG-380 named-version events.
- Rationale: events are append-only and survive reopen; no schema migration is needed.
- Alternatives: the revision reason text (rejected: the final revision is written before the stop is known and is
  immutable); a new table (rejected: migration for one record).

## R3 Reopen view
- Decision: `midigenesis_ws history` shows the record on that revision.
- Rationale: the history is where a person looks at a branch's versions; the studio view is a later split.
