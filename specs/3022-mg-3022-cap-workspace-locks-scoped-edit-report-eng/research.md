# Research: MG-3022

## R1 Intended notes
- Decision: `changedNoteIds(proposal.base, proposal.result)`; outside = `outOfScopeNoteIds(proposal.base, proposal.result, scope)`; intended = changed minus outside; split by presence in base/result into added, removed, altered.
- Rationale: the same MG-655 rule the commit path applies, so "outside" equals what the commit refuses.

## R2 Actual notes
- Decision: `changedNoteIds(before.envelope.score, after.envelope.score)` when the commit succeeded; empty on refusal.

## R3 Prior score kept
- Decision: compare `before.revision.id` and `before.revision.envelopeHash` (the stored content hash) with the head read after; kept = both equal. If the after-read fails, `priorKept` is unknown (`std::nullopt`), never true.

## R4 Variants beside the existing calls
- Decision: new functions; existing ones untouched, so their tests and callers are unchanged.
