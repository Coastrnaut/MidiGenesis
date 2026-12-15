# Research: MG-3590

## R1 One store
- Decision: extend MG-363 storage with a versioned record `mg.candidate/2` carrying the MG-3578 fields; keep v1 readable.
- Rationale: Studio 2.0 forbids competing stores; MG-363 already persists blobs in the workspace and is listed by MCP.
- Alternatives: separate file store for MG-3578 (rejected: a second durable store).

## R2 Reservation durability
- Decision: reservations are in memory only; on reopen every candidate is unreserved and unapproved unless its approval
  was confirmed (confirmed approvals are saved). A crash between commit and confirm is detected on reopen: if the head
  version's score hash equals the candidate's result hash and its change label names the candidate id, the approval is
  confirmed; otherwise it stays unapproved.
- Rationale: Studio 2.0 persists before display and never auto-applies; this recovers the one ambiguous window safely.

## R3 Theme clone placement
- Decision: clone inside the candidate's working plan copy before the motif edit (MG-3577 cloneThemeForCell), so the song
  changes only at Apply.

## R4 Autonomy
- Decision: the loop already works on a draft branch and refuses promotion (`orch.auto.promotion_refused`); kept steps
  are recorded as candidates on that branch; no change to promotion code beyond tests.

## R5 Orphans
- Decision: a candidate whose base version is no longer reachable is listed as `candidate.orphan` and refused on Apply.
