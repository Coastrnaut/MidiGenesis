# Research: MG-1980

- Decision: record the rejected turn on the repair request event. Rationale: it is written before the send in one
  transaction, so a crash or provider failure after it still leaves the record; no new event kind for readers to learn.
  Alternative: a new `plan.llm.rejected` event (rejected: one more event kind for every reader, archive and census).
- Decision: top-level `localOnlyDraft` on the request event. Rationale: the SQLite archive scrub matches `$.localOnlyDraft`
  on any event, so the text is left out of portable archives with no store change. Alternative: nested hash (would leak
  the text into archives).
- Decision: the final refused turn comes from today's result event. Rationale: no second copy of the same text (FR-002).
- Decision: codes = refusal reason codes (`check.reasons`), clipped by the existing reason limit with a dropped count.
- Decision: the CLI prints codes and `text_sha256`, never the text. Rationale: keeps CLI output free of model text that
  the person did not ask to see; the hash lets a reader match the local blob.

Planted faults (for tasks.md): F1 the rejected turn is not written when the repair later succeeds; F2 the rejected text is
stored under a nested key (archive keeps it); F3 the reader takes the codes of the last turn for every turn.
