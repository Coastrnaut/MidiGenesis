# Research

## R1 Where the context lives
- Decision: a value `ProposalContext` built at proposal time from the snapshot (revision id + token) and the
  proposal's scope; kept beside `edit::ScopedProposal` (generators stays free of workspace types).
- Alternatives: adding workspace ids to `ScopedProposal` (would couple generators to workspace); a stored proposal
  record (the MG-1059 set is an in-memory value; persistence is not asked for).

## R2 How changes are found
- Decision: compare base and head scores directly (chords by overlap with each bar, key/keyChanges, time map tempos
  and meters, section boundaries, notes by start tick in range per track id).
- Alternatives: revision diff summaries (MG-383) are textual and not bar-exact for chords.

## R3 Flag or refuse
- Decision: refuse (`ws.proposal.context_stale`), conservative choice allowed by AC-1.
