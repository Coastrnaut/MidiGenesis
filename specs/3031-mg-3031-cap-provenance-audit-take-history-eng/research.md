# Research: MG-3031

## R1 Where the take facts live
- Decision: read `attempt-N/post.json` (`built`, `outputs.midi`, `reasons`, `kind`, `state`) and `attempt-N/song.mid`.
- Rationale: `factory post` writes exactly these (src/orchestration/factory_post.cpp computeAttempt); no new record.
- Alternatives: the song's events.jsonl (checked by `factory state`, out of scope by clarification).

## R2 Take integrity
- Decision: SHA-256 of song.mid bytes compared with `outputs.midi`; a mismatch is `factory.take.differs`, an absent file `factory.take.missing`.
- Rationale: a link to changed bytes is worse than no link (US2).

## R3 Not built detail
- Decision: `factory.take.not_built` carries the codes of the post record's `reasons` (e.g. `factory.reply.no_chart` or the chart-check codes), in record order.
- Alternatives: re-run the chart check (rejected: read only, and the record already holds the result).

## R4 Exit codes
- Decision: 0 clean, 5 when any entry is missing/differs/unreadable, 2 usage, 3 I/O (the other factory verbs' mapping).

## R5 Split
- Runner-side dispatch decisions (zero-request refusals; cutoff vs timeout vs exhausted repair) live outside the song folder: follow-up id.
